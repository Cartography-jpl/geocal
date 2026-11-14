#pragma once
#include <string>
#include <boost/shared_ptr.hpp>
#include <boost/version.hpp>
// Before 1.88, process v2 is header only, and by default uses
// boost::filesystem, which needs the compiled boost_filesystem library.
// Have it use std::filesystem instead. From 1.88 on it is a compiled
// library, and the way it was built decides, so leave it alone.
#if BOOST_VERSION < 108800 && !defined(BOOST_PROCESS_USE_STD_FS)
#define BOOST_PROCESS_USE_STD_FS
#endif
// Newer boost (1.88 and later) makes process v2 the default and has no
// separate v2 header, older boost has a separate header. The namespace
// boost::process::v2 can be used in both.
#if defined(__has_include) && !__has_include(<boost/process/v2.hpp>)
#include <boost/process.hpp>
#else
#include <boost/process/v2.hpp>
#endif
#include <boost/asio.hpp>
#include <sstream>
#include <vector>
#include <cstdio>
#include <csignal>
#include <ctime>
#include <pthread.h>
#include "geocal_exception.h"
#include "serialize_function.h"

namespace GeoCal {
//-----------------------------------------------------------------------
/// Block SIGPIPE in this thread while it exists. Writing to a pipe whose
/// reader has exited (e.g. a process that fails without reading its
/// input) raises SIGPIPE, which kills a program that doesn't ignore it
/// (python ignores it, a C++ program by default doesn't). With it blocked
/// the write fails with EPIPE instead. A SIGPIPE raised meanwhile is
/// discarded when this is destroyed, unless one was already pending.
//-----------------------------------------------------------------------

class BoostPcallBlockSigpipe {
public:
  BoostPcallBlockSigpipe()
  {
    sigemptyset(&set);
    sigaddset(&set, SIGPIPE);
    sigset_t pend;
    sigpending(&pend);
    was_pending = sigismember(&pend, SIGPIPE) == 1;
    pthread_sigmask(SIG_BLOCK, &set, &old);
  }
  BoostPcallBlockSigpipe(const BoostPcallBlockSigpipe&) = delete;
  BoostPcallBlockSigpipe& operator=(const BoostPcallBlockSigpipe&) = delete;
  ~BoostPcallBlockSigpipe()
  {
    if(!was_pending) {
      sigset_t pend;
      sigpending(&pend);
      if(sigismember(&pend, SIGPIPE) == 1) {
        timespec zero = {.tv_sec = 0, .tv_nsec = 0};
        sigtimedwait(&set, nullptr, &zero);
      }
    }
    pthread_sigmask(SIG_SETMASK, &old, nullptr);
  }
private:
  sigset_t set{}, old{};
  bool was_pending;
};

//-----------------------------------------------------------------------
/// Run Command, optionally passing In to stdin and capturing stdout in
/// Out. If In is null, stdin is inherited, if Out is null stdout is
/// inherited.
///
/// The Command is split on whitespace into the executable and its
/// arguments, the executable is searched for on the path. Throws an
/// exception if the process can't be found or returns a non-zero exit
/// status.
///
/// This uses boost process v2 (available in boost 1.80 and later).
//-----------------------------------------------------------------------
inline void boost_pcall_run(const std::vector<std::string>& Command,
                            const std::string* In, std::string* Out)
{
  namespace bp = boost::process::v2;
  namespace asio = boost::asio;
  std::vector<std::string> args = Command;
  if(args.empty())
    throw Exception("Empty command passed to boost_pcall");
  auto exec = bp::environment::find_executable(args[0]);
  if(exec.empty()) {
    Exception e;
    e << "Could not find " << args[0] << " in boost_pcall";
    throw e;
  }
  args.erase(args.begin());
  BoostPcallBlockSigpipe block_sigpipe;
  asio::io_context ctx;
  asio::writable_pipe pin(ctx);
  asio::readable_pipe pout(ctx);
  // Note the process_stdio needs to be constructed in place with the pipes,
  // moving or assigning one closes the child end of the pipes.
  bp::process c =
      In ? (Out ? bp::process(
                      ctx, exec, args,
                      bp::process_stdio{.in = pin, .out = pout, .err = {}})
                : bp::process(
                      ctx, exec, args,
                      bp::process_stdio{.in = pin, .out = {}, .err = {}}))
         : bp::process(ctx, exec, args,
                       bp::process_stdio{.in = {}, .out = pout, .err = {}});
  // We need to write stdin and read stdout at the same time. If we write
  // all of stdin first, the process can block writing to a full stdout
  // pipe while we are blocked writing to a full stdin pipe (a deadlock for
  // anything larger than the pipe buffer). So do these asynchronously.
  boost::system::error_code write_ec, read_ec;
  if(In)
    asio::async_write(pin, asio::buffer(*In),
                      [&](const boost::system::error_code& ec, std::size_t) {
                        write_ec = ec;
                        // Our various programs wait for stdin to have a EOF
                        // before running (since data is binary, no other marker).
                        // So explicitly close the pipe here.
                        pin.close();
                      });
  if(Out)
    // This sucks up all the data the process writes out until it
    // finishes and stdout gets an EOF when it is closed.
    asio::async_read(pout, asio::dynamic_buffer(*Out),
                     [&](const boost::system::error_code& ec, std::size_t) {
                       read_ec = ec;
                     });
  ctx.run();
  // A process that exits without reading all its input gives a broken
  // pipe; whether that is an error is decided by its exit status below.
  if(write_ec && write_ec != asio::error::broken_pipe)
    throw Exception("Trouble writing input in boost_pcall: " +
                    write_ec.message());
  if(read_ec && read_ec != asio::error::eof)
    throw Exception("Trouble reading output in boost_pcall: " +
                    read_ec.message());
  c.wait();
  if(c.exit_code() != 0) {
    Exception e;
    e << "Trouble calling";
    for(const std::string& a : Command)
      e << " " << a;
    e << " in boost_pcall";
    throw e;
  }
}

//-----------------------------------------------------------------------
/// Split a command at white space into the program and its arguments.
/// This is only for commands we write ourselves. A command with a file
/// name or anything else that comes from outside should be passed as
/// a vector, since a name can have a space in it.
//-----------------------------------------------------------------------

inline std::vector<std::string> boost_pcall_split(const std::string& Command)
{
  std::istringstream is(Command);
  std::vector<std::string> args;
  std::string a;
  while(is >> a)
    args.push_back(a);
  return args;
}

inline void boost_pcall_run(const std::string& Command, const std::string* In,
                            std::string* Out)
{
  boost_pcall_run(boost_pcall_split(Command), In, Out);
}

//-----------------------------------------------------------------------
/// This is a simple process call, where we pass a boost serialized
/// object to a process and receive back a boost serialized
/// object. This is meant for short utility programs where something
/// is much easier to do in python than in C++, e.g., boost_nitf_rsm.
///
/// The Command can include arguments (e.g., boost_nitf_rsm to_nitf \<fname\>).
//-----------------------------------------------------------------------
template<class In, class Out>
boost::shared_ptr<Out> boost_pcall(const std::vector<std::string>& Command,
                                   const boost::shared_ptr<In>& Din)
{
  std::string data = serialize_write_binary(Din);
  std::string res;
  boost_pcall_run(Command, &data, &res);
  return serialize_read_binary_string<Out>(res);
}

template<class Out>
boost::shared_ptr<Out> boost_pcall(const std::vector<std::string>& Command)
{
  std::string res;
  boost_pcall_run(Command, nullptr, &res);
  return serialize_read_binary_string<Out>(res);
}

template<class In>
void boost_pcall_noret(const std::vector<std::string>& Command,
                       const boost::shared_ptr<In>& Din)
{
  std::string data = serialize_write_binary(Din);
  boost_pcall_run(Command, &data, nullptr);
}

// The same, for a command we write ourselves, split at white space.

template<class In, class Out>
boost::shared_ptr<Out> boost_pcall(const std::string& Command,
                                   const boost::shared_ptr<In>& Din)
{
  return boost_pcall<In, Out>(boost_pcall_split(Command), Din);
}

template<class Out>
boost::shared_ptr<Out> boost_pcall(const std::string& Command)
{
  return boost_pcall<Out>(boost_pcall_split(Command));
}

template<class In>
void boost_pcall_noret(const std::string& Command,
                       const boost::shared_ptr<In>& Din)
{
  boost_pcall_noret(boost_pcall_split(Command), Din);
}
}
