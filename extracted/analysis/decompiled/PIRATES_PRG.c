// ===== _start @ 00010000

/* Mark Williams C crt0 (TOS entry; basepage at 4(SP)). Builds the pointer vectors after the BSS
   (_argvbase): envp from the environment strings up to an "ARGV" entry (ARGV=xxx: _iovector =
   xxx), then argv from the strings after it; without ARGV, argv = {_cmdname, the space-separated
   words of the basepage command tail}. SP = the argv end + _stksize (640), p_hitpa = SP, Mshrink
   to that size. Without ARGV: handle 4 = dup(2) (aux), handle 2 = dup(0) (console). A6 = 0,
   exit(main(argc, argv, envp)). Quirk: an empty environment skips the code that clears D3, so the
   dup test reads D3 as TOS left it. */

void _start(BASEPAGE *basepage)

{
  char **argv;
  short result;
  char **unaff_D3;
  char **vecNext;
  char **vec;
  void *stackTop;
  char *entry;
  char c;
  char *p;
  char *s;
  
  _argvbase = (char **)(basepage->p_blen + (long)basepage->p_bbase);
  s = basepage->p_env;
  argv = (char **)0x0;
  vec = _argvbase;
  if (*s != '\0') {
    *_argvbase = s;
    do {
      entry = s;
      vecNext = vec;
      vec = vecNext + 1;
      p = *vecNext;
      do {
        s = p + 1;
        c = *p;
        p = s;
      } while (c != '\0');
      *vec = s;
      if (*s == '\0') goto LAB_00010064;
    } while ((((*entry != 'A') || (entry[1] != 'R')) || (entry[2] != 'G')) || (entry[3] != 'V'));
    if ((entry[4] == '=') && (entry[5] != '\0')) {
      _iovector = entry + 5;
    }
    argv = vecNext + 2;
    *vec = (char *)0x0;
    *argv = s;
    vecNext = argv;
    do {
      vec = vecNext + 1;
      s = *vecNext;
      do {
        p = s + 1;
        c = *s;
        s = p;
      } while (c != '\0');
      *vec = p;
      vecNext = vec;
    } while (*p != '\0');
LAB_00010064:
    unaff_D3 = argv;
    if (argv != (char **)0x0) goto LAB_0001009a;
  }
  argv = vec + 1;
  *vec = (char *)0x0;
  *argv = _cmdname;
  basepage->p_cmdlin[(int)(char)basepage->p_cmdlen] = '\0';
  vecNext = vec + 2;
  s = basepage->p_cmdlin;
  while( true ) {
    p = s;
    vec = vecNext;
    if (*p == '\0') break;
    s = p + 1;
    if (*p != ' ') {
      vec = vecNext + 1;
      *vecNext = p;
      do {
        s = p;
        if (*s == '\0') goto LAB_0001009a;
        p = s + 1;
      } while (*s != ' ');
      *s = '\0';
      vecNext = vec;
      s = s + 1;
    }
  }
LAB_0001009a:
  vecNext = vec + 1;
  *vec = (char *)0x0;
  stackTop = (void *)(_stksize + (long)vecNext);
  _stksize = (long)vecNext;
  basepage->p_hitpa = stackTop;
  *(BASEPAGE **)((long)stackTop + -4) = basepage;
  *(char ***)((long)stackTop + -8) = _argvbase;
  *(char ***)((long)stackTop + -0xc) = argv;
  *(int *)((long)stackTop + -0xe) = (int)((long)vecNext - (long)argv >> 2) + -1;
  *(long *)((long)stackTop + -0x12) = (long)stackTop - (long)basepage;
  *(BASEPAGE **)((long)stackTop + -0x16) = basepage;
  *(undefined2 *)((long)stackTop + -0x18) = 0;
  *(undefined2 *)((long)stackTop + -0x1a) = 0x4a;
  Mshrink(*(short *)((long)stackTop + -0x18),*(void **)((long)stackTop + -0x16),
          *(long *)((long)stackTop + -0x12));
  if (unaff_D3 == (char **)0x0) {
    *(undefined2 *)((long)stackTop + -0x10) = 4;
    *(undefined2 *)((long)stackTop + -0x12) = 2;
    *(undefined4 *)((long)stackTop + -0x16) = 0x100e8;
    result = dup(*(short *)((long)stackTop + -0x12));
    *(short *)((long)stackTop + -0x12) = result;
    *(undefined4 *)((long)stackTop + -0x16) = 0x100f0;
    dup2(*(short *)((long)stackTop + -0x12),*(short *)((long)stackTop + -0x10));
    *(undefined2 *)((long)stackTop + -0x10) = 2;
    *(undefined2 *)((long)stackTop + -0x12) = 0;
    *(undefined4 *)((long)stackTop + -0x16) = 0x100fe;
    result = dup(*(short *)((long)stackTop + -0x12));
    *(short *)((long)stackTop + -0x12) = result;
    *(undefined4 *)((long)stackTop + -0x16) = 0x10106;
    dup2(*(short *)((long)stackTop + -0x12),*(short *)((long)stackTop + -0x10));
  }
  *(undefined4 *)((long)stackTop + -0x12) = 0x10110;
  result = main(*(short *)((long)stackTop + -0xe),*(char ***)((long)stackTop + -0xc),
                *(char ***)((long)stackTop + -8));
  *(short *)((long)stackTop + -6) = result;
                    /* WARNING: Subroutine does not return */
  *(undefined1 **)((long)stackTop + -10) = &_start_after_exit;
  exit(*(short *)((long)stackTop + -6));
}


// ===== main @ 00010122

/* PIRATES.PRG - the loader.
   Hides the mouse, blacks out the palette, switches to low resolution,
   shows the logo from XPIRATES.REZ, fades it in, then runs PIRATES.DAT.
   [source: main.c]
   ---- analysis note:
   The loader. Line-A init + hide mouse; save the 16 colours while setting them to black
   (Setcolor(i, 0)); save the resolution and switch to low. Malloc(0x4800) (Pterm(1) if it fails).
   If the current drive is a floppy (Dgetdrv < 2): Dsetdrv(0) unless already A:, Dsetpath("\").
   XPIRATES.REZ: Fseek 4, read the 32-byte palette and the 18432-byte (0x4800) logo, close; any
   error -> Pterm(1). Copy the logo (192 x 192, 96 bytes a row) to Physbase at x = 64, y = 0 (160
   bytes a row), Mfree, FadeInPalette(logo palette), Setpalette. InstallJunkVectors, Pexec(0,
   "PIRATES.DAT", "", ""), RestoreVectors, restore palette and resolution; returns the game's exit
   code. The logo stays on screen while PIRATES.DAT loads. */

short main(short argc,char **argv,char **envp)

{
  ushort oldColor;
  short rez;
  byte *buf;
  long result;
  short fd;
  void *screen;
  short x;
  short i;
  short row;
  byte *dst;
  byte *src;
  short unused;
  short handle;
  char *logoBuf;
  ushort logoPalette [16];
  short savedRez;
  ushort savedPalette [16];
  
  LineA_InitHideMouse();
  for (i = 0; i < 0x10; i = i + 1) {
    oldColor = Setcolor(i,0);
    savedPalette[i] = oldColor;
  }
  rez = Getrez();
  Setscreen((void *)0xffffffff,(void *)0xffffffff,0);
  buf = Malloc(0x4800);
  if (buf == (byte *)0x0) {
                    /* WARNING: Subroutine does not return */
    Pterm(1);
  }
  result = Dgetdrv();
  if (result < 2) {
    result = Dgetdrv();
    if (result != 0) {
      Dsetdrv(0);
    }
    Dsetpath(s_root);
  }
  result = Fopen(s_XPIRATES_REZ,0);
  fd = (short)result;
  if (fd < 0) {
                    /* WARNING: Subroutine does not return */
    Pterm(1);
  }
  Fseek(4,fd,0);
  result = Fread(fd,0x20,logoPalette);
  if (result != 0x20) {
                    /* WARNING: Subroutine does not return */
    Pterm(1);
  }
  result = Fread(fd,0x4800,buf);
  if (result != 0x4800) {
                    /* WARNING: Subroutine does not return */
    Pterm(1);
  }
  result = Fclose(fd);
  if (result != 0) {
                    /* WARNING: Subroutine does not return */
    Pterm(1);
  }
  screen = Physbase();
  dst = (byte *)((long)screen + 0x20);
  src = buf;
  for (row = 0; row < 0xc0; row = row + 1) {
    for (x = 0; x < 0x60; x = x + 1) {
      *dst = *src;
      dst = dst + 1;
      src = src + 1;
    }
    dst = dst + 0x40;
  }
  Mfree(buf);
  FadeInPalette(logoPalette);
  Setpalette(logoPalette);
  InstallJunkVectors();
  result = Pexec(0,s_PIRATES_DAT,&pexec_cmdline,pexec_env);
  RestoreVectors();
  Setpalette(savedPalette);
  Setscreen((void *)0xffffffff,(void *)0xffffffff,rez);
  return (short)result;
}


// ===== FadeInPalette @ 00010328

/* Fades the palette from black to target in 7 steps. cur starts all 0; for level 7..1, for each
   of the 16 colours: each RGB component whose target value is >= level is raised by one (so every
   component reaches its target at level 1), then Setpalette(cur) and a busy loop of level * 100.
   Setpalette and the delay run once per colour, not once per level. */

void FadeInPalette(ushort *target)

{
  ushort *targetp;
  ushort *curp;
  short delayEnd;
  short delay;
  short component;
  short i;
  short level;
  ushort cur [16];
  
  curp = cur;
  for (level = 0; level < 0x10; level = level + 1) {
    *curp = 0;
    curp = curp + 1;
  }
  for (level = 7; 0 < level; level = level + -1) {
    curp = cur;
    targetp = target;
    for (i = 0; i < 0x10; i = i + 1) {
      if (level <= (int)(*targetp & 0x700) >> 8) {
        *curp = (((int)(*curp & 0x700) >> 8) + 1) * 0x100 | *curp & 0x77;
      }
      if (level <= (int)(*targetp & 0x70) >> 4) {
        *curp = (((int)(*curp & 0x70) >> 4) + 1) * 0x10 | *curp & 0x707;
      }
      if (level <= (int)(*targetp & 7)) {
        *curp = (*curp & 7) + 1 | *curp & 0x770;
      }
      Setpalette(cur);
      for (delay = 0; delay < level * 100; delay = delay + 1) {
      }
      curp = curp + 1;
      targetp = targetp + 1;
    }
  }
  return;
}


// ===== SupexecRestOfCaller @ 0001047e

/* Called with BSR as the first instruction of a routine: Supexec(return address), so the rest of
   the caller runs in supervisor mode. When it returns, ADDQ #6 drops the opcode and the BSR
   return address and the RTS returns to the caller's caller. */

void SupexecRestOfCaller(void)

{
  void *in_stack_00000000;
  
  Supexec(in_stack_00000000);
  return;
}


// ===== InstallJunkVectors @ 00010488

/* Anti-debug. Supervisor (SupexecRestOfCaller). Saves 14 vectors to saved_vectors and loads each
   with 4 bytes of copyright_and_vector_junk, OR 1: illegalInstruction 0x10 'Pira' 0x50697261,
   trace 0x24 's! S' 0x73212053, trap0 0x80 'T co' 0x5420636F, trap3..trap12 0x8C..0xB0 'pyri' ..
   'oftw', trap15 0xBC 'are.' | 1 = 0x6172652F. Bytes 4..5 ('te') are skipped. The values are odd,
   so a breakpoint (ILLEGAL), single step (trace) or one of these traps ends in an address error.
   PIRATES.DAT checks them by CRC (VerifyLoaderVectors_A / _B, the trace vector also seeds a code
   CRC).
   ---- C version (vectors.c, C_CODE):
   the work of InstallJunkVectors, in supervisor mode: saves the 14
   vectors and puts in the junk values. */

void InstallJunkVectors(void)

{
  short n;
  ulong *src;
  ulong *srcNext;
  void **vec;
  void **save;
  void **saveNext;
  
  SupexecRestOfCaller();
  saved_vectors[0] = gVectors.illegalInstruction;
  gVectors.illegalInstruction = (void *)(copyright_and_vector_junk._0_4_ | 1);
  saved_vectors[1] = gVectors.trace;
  gVectors.trace = (void *)(copyright_and_vector_junk._6_4_ | 1);
  saved_vectors[2] = gVectors.trap0;
  src = (ulong *)(copyright_and_vector_junk + 0xe);
  gVectors.trap0 = (void *)(copyright_and_vector_junk._10_4_ | 1);
  n = 9;
  vec = &gVectors.trap3;
  save = saved_vectors + 3;
  do {
    saveNext = save + 1;
    *save = *vec;
    srcNext = src + 1;
    *vec = (void *)*src;
    *vec = (void *)((ulong)*vec | 1);
    n = n + -1;
    src = srcNext;
    vec = vec + 1;
    save = saveNext;
  } while (n != -1);
  *saveNext = gVectors.trap15;
  gVectors.trap15 = (void *)(*srcNext | 1);
  return;
}


// ===== RestoreVectors @ 000104f0

/* Supervisor (SupexecRestOfCaller). Puts the 14 vectors from saved_vectors back after PIRATES.DAT
   has returned.
   ---- C version (vectors.c, C_CODE):
   the work of RestoreVectors, in supervisor mode: puts back the 14
   vectors InstallSuper saved. */

void RestoreVectors(void)

{
  short n;
  void **save;
  void **saveNext;
  void **vec;
  
  SupexecRestOfCaller();
  gVectors.illegalInstruction = saved_vectors[0];
  gVectors.trace = saved_vectors[1];
  gVectors.trap0 = saved_vectors[2];
  n = 9;
  save = saved_vectors + 3;
  vec = &gVectors.trap3;
  do {
    saveNext = save + 1;
    *vec = *save;
    n = n + -1;
    save = saveNext;
    vec = vec + 1;
  } while (n != -1);
  gVectors.trap15 = *saveNext;
  return;
}


// ===== exit @ 00010518

/* Mark Williams C libc 3.0.9: exit.o. _finish(), then _exit(status). */

void exit(short status)

{
  _finish();
                    /* WARNING: Subroutine does not return */
  _exit(status);
}


// ===== _finish @ 00010532

/* Mark Williams C libc 3.0.9: _finish.o. Empty clean-up hook (no stdio linked). */

void _finish(void)

{
  return;
}


// ===== _exit @ 0001053a

/* Mark Williams C libc 3.0.9: _exit.o. Pterm(status). */

void _exit(short status)

{
                    /* WARNING: Subroutine does not return */
  Pterm(status);
}


// ===== dup @ 0001054e

/* Mark Williams C libc 3.0.9: dup.o. Fdup(fd); on error _seterrno. Copies the handle type letter
   of fd (_getfhtype) to the new handle. Returns the new handle or -1. */

short dup(short fd)

{
  long rc;
  short newFd;
  short type;
  long err;
  
  rc = Fdup(fd);
  newFd = (short)rc;
  if (newFd < 0) {
    err = _seterrno((long)newFd);
    newFd = (short)err;
  }
  else {
    type = _getfhtype(fd);
    if (-1 < type) {
      _setfhtype(newFd,type);
    }
  }
  return newFd;
}


// ===== dup2 @ 0001059c

/* Mark Williams C libc 3.0.9: dup2.o. Fforce(fd2, fd): standard handle fd2 now refers to fd;
   copies fd's type letter to fd2. Returns fd2, or -1 (_seterrno). */

short dup2(short fd,short fd2)

{
  long rc;
  short type;
  long err;
  
  rc = Fforce(fd2,fd);
  if (((int)rc == 0) && (type = _getfhtype(fd), -1 < type)) {
    _setfhtype(fd2,type);
    return fd2;
  }
  err = _seterrno((long)(int)rc);
  return (short)err;
}


// ===== _getfhtype @ 000105f4

/* Mark Williams C libc 3.0.9: _fhtype.o. Type letter of handle fh: -1 'C', -2 'A', -3 'P', 0.. =
   _iovector[fh]; -1 when fh is past the end of _iovector. */

short _getfhtype(short fh)

{
  short type;
  char *p;
  char c;
  
  switch(fh) {
  case -3:
    type = 0x50;
    break;
  case -2:
    type = 0x41;
    break;
  case -1:
    type = 0x43;
    break;
  default:
    if (-1 < fh) {
      p = _iovector;
      do {
        if (fh < 1) {
          if (*p != '\0') {
            return (int)*p;
          }
          break;
        }
        c = *p;
        p = p + 1;
        fh = fh + -1;
      } while (c != '\0');
    }
    type = -1;
  }
  return type;
}


// ===== _setfhtype @ 0001064c

/* Mark Williams C libc 3.0.9: _fhtype.o. _iovector[fh] = fc if fh is inside the string. */

void _setfhtype(short fh,short fc)

{
  char *p;
  char c;
  
  if (-1 < fh) {
    p = _iovector;
    do {
      if (fh < 1) {
        if (*p == '\0') {
          return;
        }
        *p = (char)fc;
        return;
      }
      c = *p;
      p = p + 1;
      fh = fh + -1;
    } while (c != '\0');
  }
  return;
}


// ===== _aliasfh @ 00010680

/* Mark Williams C libc 3.0.9: _fhtype.o. Never called. For fh -1 / -2 / -3 (console, aux,
   printer): dup() of the first handle whose _iovector letter is 'C' / 'A' / 'P'; -35 if none, -37
   for another fh. */

short _aliasfh(short fh)

{
  short newFd;
  char letter;
  char *p;
  
  switch(fh) {
  case -3:
    letter = 'P';
    break;
  case -2:
    letter = 'A';
    break;
  case -1:
    letter = 'C';
    break;
  default:
    return -0x25;
  }
  p = _iovector;
  while( true ) {
    if (*p == letter) {
      newFd = dup((int)p - (int)_iovector);
      return newFd;
    }
    if (*p == '\0') break;
    p = p + 1;
  }
  return -0x23;
}


// ===== _seterrno @ 000106e8

/* Mark Williams C libc 3.0.9: _seterrno.o. A negative GEMDOS result e: errno = -e, returns -1;
   otherwise returns e. */

long _seterrno(long e)

{
  if (e < 0) {
    errno = -(int)e;
    e = -1;
  }
  return e;
}


// ===== Physbase @ 00f00008

/* XBIOS 2: physical screen address (stub for the decompiler) */

void * Physbase(void)

{
  void *in_D0;
  
  return in_D0;
}


// ===== Getrez @ 00f00010

/* XBIOS 4: current resolution (0 low, 1 medium, 2 high) (stub for the decompiler) */

short Getrez(void)

{
  short in_D0w;
  
  return in_D0w;
}


// ===== Setscreen @ 00f00014

/* XBIOS 5: set logical / physical screen (-1 keeps it) and resolution (-1 keeps it) (stub for the
   decompiler) */

void Setscreen(void *logLoc,void *physLoc,short rez)

{
  return;
}


// ===== Setpalette @ 00f00018

/* XBIOS 6: load 16 colour words at the next VBL (stub for the decompiler) */

void Setpalette(ushort *palette)

{
  return;
}


// ===== Setcolor @ 00f0001c

/* XBIOS 7: set colour colorNum (color -1 only reads it); returns the old colour (stub for the
   decompiler) */

ushort Setcolor(short colorNum,short color)

{
  ushort in_D0w;
  
  return in_D0w;
}


// ===== Supexec @ 00f00098

/* XBIOS 38: call func in supervisor mode (stub for the decompiler) */

long Supexec(void *func)

{
  long in_D0;
  
  return in_D0;
}


// ===== Dsetdrv @ 00f00138

/* GEMDOS 0x0E: set the current drive; returns the drive bit map (stub for the decompiler) */

long Dsetdrv(short drive)

{
  long in_D0;
  
  return in_D0;
}


// ===== Dgetdrv @ 00f00164

/* GEMDOS 0x19: current drive (0 = A:) (stub for the decompiler) */

long Dgetdrv(void)

{
  long in_D0;
  
  return in_D0;
}


// ===== Dsetpath @ 00f001ec

/* GEMDOS 0x3B: set the current directory of the current drive (stub for the decompiler) */

long Dsetpath(char *path)

{
  long in_D0;
  
  return in_D0;
}


// ===== Fopen @ 00f001f4

/* GEMDOS 0x3D: open a file (mode 0 read); handle or negative error (stub for the decompiler) */

long Fopen(char *name,short mode)

{
  long in_D0;
  
  return in_D0;
}


// ===== Fclose @ 00f001f8

/* GEMDOS 0x3E: close a file (stub for the decompiler) */

long Fclose(short handle)

{
  long in_D0;
  
  return in_D0;
}


// ===== Fread @ 00f001fc

/* GEMDOS 0x3F: read count bytes; bytes read or error (stub for the decompiler) */

long Fread(short handle,long count,void *buf)

{
  long in_D0;
  
  return in_D0;
}


// ===== Fseek @ 00f00208

/* GEMDOS 0x42: seek (mode 0 start, 1 current, 2 end); new position (stub for the decompiler) */

long Fseek(long offset,short handle,short mode)

{
  long in_D0;
  
  return in_D0;
}


// ===== Fdup @ 00f00214

/* GEMDOS 0x45: duplicate a standard handle (stub for the decompiler) */

long Fdup(short handle)

{
  long in_D0;
  
  return in_D0;
}


// ===== Fforce @ 00f00218

/* GEMDOS 0x46: redirect standard handle std to handle (stub for the decompiler) */

long Fforce(short std,short handle)

{
  long in_D0;
  
  return in_D0;
}


// ===== Malloc @ 00f00220

/* GEMDOS 0x48: allocate size bytes (-1: largest free block); 0 if none (stub for the decompiler) */

void * Malloc(long size)

{
  void *in_D0;
  
  return in_D0;
}


// ===== Mfree @ 00f00224

/* GEMDOS 0x49: free a Malloc block (stub for the decompiler) */

long Mfree(void *block)

{
  long in_D0;
  
  return in_D0;
}


// ===== Mshrink @ 00f00228

/* GEMDOS 0x4A: shrink a block (first word 0) (stub for the decompiler) */

long Mshrink(short zero,void *block,long size)

{
  long in_D0;
  
  return in_D0;
}


// ===== Pexec @ 00f0022c

/* GEMDOS 0x4B: mode 0 = load and go; returns the child's exit code (or a negative error) (stub for
   the decompiler) */

long Pexec(short mode,char *name,char *cmdline,char *env)

{
  long in_D0;
  
  return in_D0;
}


// ===== Pterm @ 00f00230

/* GEMDOS 0x4C: terminate with code (does not return) (stub for the decompiler) */

void Pterm(short code)

{
  return;
}


// ===== LineA_InitHideMouse @ 00f00400

/* Stand-in for the loader's 0x10474: $A000 Line-A init, $A00A hide the mouse (the GEM mouse stays
   hidden while PIRATES.DAT runs; the game draws its own cursor). Stub for the decompiler
   (ApplyLoaderPRG.java).
   ---- C version (linea.c, C_CODE):
   Line-A init, then hide the mouse (runs lineaInitHide). */

void LineA_InitHideMouse(void)

{
  return;
}


