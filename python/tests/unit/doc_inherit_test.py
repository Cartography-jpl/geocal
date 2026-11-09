import pytest

from geocal import doc_inherit


class Base:
    def method(self):
        """Base docstring."""
        return "base"


class Derived(Base):
    @doc_inherit
    def method(self):
        return "derived"


class NoParent:
    @doc_inherit
    def orphan(self):
        return 1


def test_doc_inherit_instance():
    d = Derived()
    assert d.method.__doc__ == "Base docstring."
    assert d.method() == "derived"
    assert d.method.__name__ == "method"


def test_doc_inherit_class():
    assert Derived.method.__doc__ == "Base docstring."
    assert Derived.method(Derived()) == "derived"


def test_doc_inherit_no_parent():
    with pytest.raises(NameError):
        _ = NoParent.orphan
    with pytest.raises(NameError):
        _ = NoParent().orphan
