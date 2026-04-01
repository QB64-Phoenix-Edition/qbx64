
clamp release 0.53
==================

clamp is Copyright (c) 2002, 2003 by Raoul M. Gough and licensed for
use and distribution without fee. Please refer to the disclaimer and
license details in the source code.

To compile the clamp preprocessor, you will need to have the boost
smart_ptr library installed. Also requires bison (although yacc might
work) and flex. You can also download a pre-built windows executable
from the web site where you got this tarball. The supplied make file
works under GNU make, and should be able to build executables directly
from .clamp input files. You might have to adjust the compiler defines
at the top of the makefile to suit your system (e.g. add a suitable -I
to the CXXFLAGS).

Limited help is provided in index.html. Please send any comments or
requests to RaoulGough@yahoo.co.uk

================


This version is patched by Bisqwit (http://iki.fi/bisqwit/), and
deviates from the original clamp in some syntax and produced code.

The list of things changed from clamp 0.53 includes, listed
in order of significance:

* Support for const-type lambda functors (and volatile)
* Puts the lambda class declarations in the file beginning
  and the actual methods in the file end, to minimize chances
  of surprising scope failures (such as class not found because
  was declared within the file).
* Support for \r in input text
* Better support for line numbering (#line) (still quite broken though)
* Created a LambdaCategory type to wrap context variable count
  and parameter count and added qualifier list within it
* Stripped needless rcsid tags
