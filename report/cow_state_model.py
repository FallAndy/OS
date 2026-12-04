"""Safe teaching model for COW invariants; this is not a Dirty COW exploit."""

from dataclasses import dataclass


@dataclass
class Page:
    value: int
    refs: int


@dataclass
class Mapping:
    page: Page
    writable: bool
    cow: bool
    originally_writable: bool


def broken_forced_write(mapping: Mapping, value: int) -> None:
    """Model the forbidden shortcut: write the shared backing page directly."""
    mapping.page.value = value


def fixed_cow_write(mapping: Mapping, value: int) -> None:
    if not mapping.originally_writable or not mapping.cow:
        raise PermissionError("read-only mapping cannot be upgraded by COW")
    if mapping.page.refs > 1:
        old = mapping.page
        old.refs -= 1
        mapping.page = Page(old.value, 1)
    mapping.cow = False
    mapping.writable = True
    mapping.page.value = value


def main() -> None:
    shared = Page(7, 2)
    parent = Mapping(shared, False, True, True)
    child = Mapping(shared, False, True, True)

    broken_forced_write(child, 9)
    assert parent.page.value == 9
    print("Broken model detected: shared-page isolation invariant violated")

    shared = Page(7, 2)
    parent = Mapping(shared, False, True, True)
    child = Mapping(shared, False, True, True)
    fixed_cow_write(child, 9)
    assert parent.page.value == 7 and child.page.value == 9
    assert parent.page.refs == 1 and child.page.refs == 1

    readonly = Mapping(Page(11, 1), False, False, False)
    try:
        fixed_cow_write(readonly, 12)
    except PermissionError:
        pass
    else:
        raise AssertionError("read-only mapping was incorrectly upgraded")

    print("Fixed model: isolation, refcount, and read-only invariants PASS")


if __name__ == "__main__":
    main()
