// OPEN
//
// Syntax 1:
//
//    S
// (  <FOR> <INPUT>
//  | <FOR> <OUTPUT>
//  | <FOR> <RANDOM>
//  | <FOR> <APPEND>
//  | <FOR> <BINARY>
//  |
// )
// (  <ACCESS> <READ> <WRITE>
//  | <ACCESS> <READ>
//  | <ACCESS> <WRITE>
//  |
// )
// (  <LOCK> <READ> <WRITE>
//  | <LOCK> <READ>
//  | <LOCK> <WRITE>
//  | <SHARED>
//  |
// )
//    <AS> F
//  ? <LEN> = N
//
//   Number of possible combinations: 6 * 4 * 5 = 120
//   This is why it might be wise to parse with parser.cc instead.


// Syntax 2:
//
//    S,F,S?,N

// B_OPEN(filename,filenumber, mode)
// B_OPEN(filename,filenumber, mode,     reclen)
// B_OPEN(filename,filenumber, mode_str)
// B_OPEN(filename,filenumber, mode_str, reclen)

// reclen is a runtime parsed integer expression
// mode_str is a runtime parsed string variable, expect "I","O","R","A","B"
// mode has bits:  mmmmllaa
//  &0x70 (mmmm):
//    0x00 for INPUT  (default access mode: 0x01)
//    0x10 for OUTPUT (default access mode: 0x12)
//    0x20 for RANDOM (default access mode: 0x23)
//    0x30 for APPEND (default access mode: 0x32)
//    0x50 for BINARY (default access mode: 0x53)
//  &0x0C (ll):
//    0x00 for SHARED
//    0x04 for LOCK READ
//    0x08 for LOCK WRITE
//    0x0C for LOCK READ WRITE
//  &0x03 (aa):
//    0x00 is invalid
//    0x01 for ACCESS READ  (default for INPUT)               - 0x01,0x21,0x51
//    0x02 for ACCESS WRITE (default for OUTPUT and APPEND)   - 0x12,0x22,0x32,0x52
//    0x03 for ACCESS READ WRITE (default for BINARY RANDOM)  - 0x01,0x11,0x21,0x31,0x51

//$TOKEN      OPEN
//$STATEMENT  "I" +0x01,F,S?,N
//$NAME       B_OPEN($3,$2,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  "O" +0x12,F,S?,N
//$NAME       B_OPEN($3,$2,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  "R" +0x23,F,S?,N
//$NAME       B_OPEN($3,$2,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  "A" +0x32,F,S?,N
//$NAME       B_OPEN($3,$2,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  "B" +0x53,F,S?,N
//$NAME       B_OPEN($3,$2,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S,F,S?,N
//$NAME       B_OPEN($3,$2,$*)
#include "macro/open_old.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <INPUT>  +0x0 <ACCESS> <READ> <WRITE> <LOCK> <READ> <WRITE> <AS> +0xF F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <INPUT>  +0x0 <ACCESS> <READ> <WRITE> <LOCK> <READ>         <AS> +0x7 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <INPUT>  +0x0 <ACCESS> <READ> <WRITE> <LOCK> <WRITE>        <AS> +0xB F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <INPUT>  +0x0 <ACCESS> <READ> <WRITE> <SHARED>              <AS> +0x3 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <INPUT>  +0x0 <ACCESS> <READ> <WRITE>                       <AS> +0x3 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <INPUT>  +0x0 <ACCESS> <READ>         <LOCK> <READ> <WRITE> <AS> +0xD F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <INPUT>  +0x0 <ACCESS> <READ>         <LOCK> <READ>         <AS> +0x5 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <INPUT>  +0x0 <ACCESS> <READ>         <LOCK> <WRITE>        <AS> +0x9 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <INPUT>  +0x0 <ACCESS> <READ>         <SHARED>              <AS> +0x1 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <INPUT>  +0x0 <ACCESS> <READ>                               <AS> +0x1 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <INPUT>  +0x0                         <LOCK> <READ> <WRITE> <AS> +0xF F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <INPUT>  +0x0                         <LOCK> <READ>         <AS> +0x7 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <INPUT>  +0x0                         <LOCK> <WRITE>        <AS> +0xB F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <INPUT>  +0x0                         <SHARED>              <AS> +0x3 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <INPUT>  +0x0                                               <AS> +0x3 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <OUTPUT> +0x10 <ACCESS> <READ> <WRITE> <LOCK> <READ> <WRITE> <AS> +0xF F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <OUTPUT> +0x10 <ACCESS> <READ> <WRITE> <LOCK> <READ>         <AS> +0x7 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <OUTPUT> +0x10 <ACCESS> <READ> <WRITE> <LOCK> <WRITE>        <AS> +0xB F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <OUTPUT> +0x10 <ACCESS> <READ> <WRITE> <SHARED>              <AS> +0x3 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <OUTPUT> +0x10 <ACCESS> <READ> <WRITE>                       <AS> +0x3 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <OUTPUT> +0x10 <ACCESS> <WRITE>        <LOCK> <READ> <WRITE> <AS> +0xE F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <OUTPUT> +0x10 <ACCESS> <WRITE>        <LOCK> <READ>         <AS> +0x6 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <OUTPUT> +0x10 <ACCESS> <WRITE>        <LOCK> <WRITE>        <AS> +0xA F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <OUTPUT> +0x10 <ACCESS> <WRITE>        <SHARED>              <AS> +0x2 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <OUTPUT> +0x10 <ACCESS> <WRITE>                              <AS> +0x2 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <OUTPUT> +0x10                         <LOCK> <READ> <WRITE> <AS> +0xF F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <OUTPUT> +0x10                         <LOCK> <READ>         <AS> +0x7 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <OUTPUT> +0x10                         <LOCK> <WRITE>        <AS> +0xB F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <OUTPUT> +0x10                         <SHARED>              <AS> +0x3 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <OUTPUT> +0x10                                               <AS> +0x3 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <RANDOM> +0x20 <ACCESS> <READ> <WRITE> <LOCK> <READ> <WRITE> <AS> +0xF F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <RANDOM> +0x20 <ACCESS> <READ> <WRITE> <LOCK> <READ>         <AS> +0x7 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <RANDOM> +0x20 <ACCESS> <READ> <WRITE> <LOCK> <WRITE>        <AS> +0xB F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <RANDOM> +0x20 <ACCESS> <READ> <WRITE> <SHARED>              <AS> +0x3 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <RANDOM> +0x20 <ACCESS> <READ> <WRITE>                       <AS> +0x3 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <RANDOM> +0x20 <ACCESS> <READ>         <LOCK> <READ> <WRITE> <AS> +0xD F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <RANDOM> +0x20 <ACCESS> <READ>         <LOCK> <READ>         <AS> +0x5 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <RANDOM> +0x20 <ACCESS> <READ>         <LOCK> <WRITE>        <AS> +0x9 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <RANDOM> +0x20 <ACCESS> <READ>         <SHARED>              <AS> +0x1 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <RANDOM> +0x20 <ACCESS> <READ>                               <AS> +0x1 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <RANDOM> +0x20 <ACCESS> <WRITE>        <LOCK> <READ> <WRITE> <AS> +0xE F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <RANDOM> +0x20 <ACCESS> <WRITE>        <LOCK> <READ>         <AS> +0x6 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <RANDOM> +0x20 <ACCESS> <WRITE>        <LOCK> <WRITE>        <AS> +0xA F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <RANDOM> +0x20 <ACCESS> <WRITE>        <SHARED>              <AS> +0x2 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <RANDOM> +0x20 <ACCESS> <WRITE>                              <AS> +0x2 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <RANDOM> +0x20                         <LOCK> <READ> <WRITE> <AS> +0xF F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <RANDOM> +0x20                         <LOCK> <READ>         <AS> +0x7 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <RANDOM> +0x20                         <LOCK> <WRITE>        <AS> +0xB F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <RANDOM> +0x20                         <SHARED>              <AS> +0x3 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <RANDOM> +0x20                                               <AS> +0x3 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <APPEND> +0x30 <ACCESS> <READ> <WRITE> <LOCK> <READ> <WRITE> <AS> +0xF F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <APPEND> +0x30 <ACCESS> <READ> <WRITE> <LOCK> <READ>         <AS> +0x7 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <APPEND> +0x30 <ACCESS> <READ> <WRITE> <LOCK> <WRITE>        <AS> +0xB F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <APPEND> +0x30 <ACCESS> <READ> <WRITE> <SHARED>              <AS> +0x3 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <APPEND> +0x30 <ACCESS> <READ> <WRITE>                       <AS> +0x3 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <APPEND> +0x30 <ACCESS> <WRITE>        <LOCK> <READ> <WRITE> <AS> +0xE F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <APPEND> +0x30 <ACCESS> <WRITE>        <LOCK> <READ>         <AS> +0x6 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <APPEND> +0x30 <ACCESS> <WRITE>        <LOCK> <WRITE>        <AS> +0xA F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <APPEND> +0x30 <ACCESS> <WRITE>        <SHARED>              <AS> +0x2 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <APPEND> +0x30 <ACCESS> <WRITE>                              <AS> +0x2 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <APPEND> +0x30                         <LOCK> <READ> <WRITE> <AS> +0xF F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <APPEND> +0x30                         <LOCK> <READ>         <AS> +0x7 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <APPEND> +0x30                         <LOCK> <WRITE>        <AS> +0xB F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <APPEND> +0x30                         <SHARED>              <AS> +0x3 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <APPEND> +0x30                                               <AS> +0x3 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <BINARY> +0x50 <ACCESS> <READ> <WRITE> <LOCK> <READ> <WRITE> <AS> +0xF F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <BINARY> +0x50 <ACCESS> <READ> <WRITE> <LOCK> <READ>         <AS> +0x7 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <BINARY> +0x50 <ACCESS> <READ> <WRITE> <LOCK> <WRITE>        <AS> +0xB F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <BINARY> +0x50 <ACCESS> <READ> <WRITE> <SHARED>              <AS> +0x3 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <BINARY> +0x50 <ACCESS> <READ> <WRITE>                       <AS> +0x3 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <BINARY> +0x50 <ACCESS> <READ>         <LOCK> <READ> <WRITE> <AS> +0xD F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <BINARY> +0x50 <ACCESS> <READ>         <LOCK> <READ>         <AS> +0x5 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <BINARY> +0x50 <ACCESS> <READ>         <LOCK> <WRITE>        <AS> +0x9 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <BINARY> +0x50 <ACCESS> <READ>         <SHARED>              <AS> +0x1 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <BINARY> +0x50 <ACCESS> <READ>                               <AS> +0x1 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <BINARY> +0x50 <ACCESS> <WRITE>        <LOCK> <READ> <WRITE> <AS> +0xE F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <BINARY> +0x50 <ACCESS> <WRITE>        <LOCK> <READ>         <AS> +0x6 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <BINARY> +0x50 <ACCESS> <WRITE>        <LOCK> <WRITE>        <AS> +0xA F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <BINARY> +0x50 <ACCESS> <WRITE>        <SHARED>              <AS> +0x2 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <BINARY> +0x50 <ACCESS> <WRITE>                              <AS> +0x2 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <BINARY> +0x50                         <LOCK> <READ> <WRITE> <AS> +0xF F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <BINARY> +0x50                         <LOCK> <READ>         <AS> +0x7 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <BINARY> +0x50                         <LOCK> <WRITE>        <AS> +0xB F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <BINARY> +0x50                         <SHARED>              <AS> +0x3 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

//$TOKEN      OPEN
//$STATEMENT  S <FOR> <BINARY> +0x50                                               <AS> +0x3 F ? <LEN> = N
//$NAME B_OPEN($1, $4, $2 | $3,$*)
#include "macro/open.hh"

