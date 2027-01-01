# a candidate for later: count the width of a quote in CalculateActualOffset()
import pathlib
p = pathlib.Path('Externals/crystaledit/editlib/ccrystaltextview.cpp'); b = p.read_bytes()
o = b"                  else if (pszChars[I] != quote)"
assert b.count(o) == 1
p.write_bytes(b.replace(o, b"                  else"))
