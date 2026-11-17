/* Load an SPK by a relative name while in kdir (as SpiceHelper::add_kernel
   does with DirChange), go back to the parent directory, then load more than
   UTSIZE=23 other binary kernels so the SPK's logical unit gets reclaimed. */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include "SpiceUsr.h"

static void check(const char* what)
{
  if(failed_c()) {
    char s[1841], l[1841];
    getmsg_c("SHORT", sizeof(s), s);
    getmsg_c("LONG", sizeof(l), l);
    printf("%s: %s\n  %s\n", what, s, l);
    reset_c();
  } else
    printf("%s: ok\n", what);
}

int main(int argc, char** argv)
{
  int relative = argc > 1 && strcmp(argv[1], "rel") == 0;
  char kname[PATH_MAX];
  SpiceDouble st[6], lt;
  erract_c("SET", 0, "RETURN");
  errprt_c("SET", 0, "NONE");
  if(relative)
    strcpy(kname, "de.bsp");
  else {
    getcwd(kname, sizeof(kname));
    strcat(kname, "/kdir/de.bsp");
  }
  chdir("kdir");
  furnsh_c(kname);
  check(relative ? "furnsh de.bsp (relative, cwd kdir)" : "furnsh kdir/de.bsp (absolute)");
  chdir("..");
  for(int i = 0; i < 30; ++i) {
    char f[100];
    sprintf(f, "kdir/p%02d.bpc", i);
    furnsh_c(f);
  }
  check("furnsh 30 PCKs");
  spkezr_c("MOON", 3.0e8, "J2000", "NONE", "EARTH", st, &lt);
  check("spkezr after loading 30 PCKs");
  return 0;
}
