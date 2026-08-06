#include "VT100.bin.h"


// WARNING: Control flow encountered unimplemented instructions

void CA_RUN(BASEPAGE *basepage)

{
  int stackPtr;
  
  stackPtr = (*(code *)&trap_gemdos)(0x4a,0,basepage,0x100);
  if (stackPtr == 0) {
    stackPtr = (*(code *)&trap_gemdos)(0x48,0x1400);
    if (stackPtr != 0) {
      register0x0000003c = (BADSPACEBASE *)CONCAT22((short)((uint)stackPtr >> 0x10),(short)stackPtr + 0x1400);
      *(undefined4 *)((int)register0x0000003c + -4) = 0xfa0064;
      main();
      PatchMemoryVars->launch_via_init_Flag = 0;
    }
  }
  *(undefined4 *)((int)register0x0000003c + -4) = 0;
  *(undefined4 *)((int)register0x0000003c + -8) = 0xfa0076;
  (*(code *)&trap_gemdos)();
                    // WARNING: Unimplemented instruction - Truncating control flow here
  halt_unimplemented();
}



// WARNING: Globals starting with '_' overlap smaller symbols at the same address

void CA_INIT(void)

{
  short *psVar1;
  code **ppcVar2;
  PATCHMEM *vars;
  
  vars = __membot;
  PatchMemoryVars = __membot;
  psVar1 = &__membot->launchFlag;
  __membot = __membot + 1;
  *psVar1 = 1;
  vars->launch_via_init_Flag = 1;
  ppcVar2 = (code **)(_vblqueue + 0x1c);
  vars->saved_functionPtr = *ppcVar2;
  *ppcVar2 = PATCHED_VBL_IRQ;
  return;
}



void PATCHED_VBL_IRQ(void)

{
  PATCHMEM *vars;
  
  vars = PatchMemoryVars;
  if (trap_gemdos != (undefined *)0x0) {
    *(undefined **)(_vblqueue + 0x1c) = PatchMemoryVars->saved_functionPtr;
    vars->saved_functionPtr = trap_gemdos;
    trap_gemdos = PATCHED_GEMDOS_TRAP;
  }
  return;
}



long PATCHED_GEMDOS_TRAP(long param_1,short param_2,...)

{
  undefined2 uVar1;
  PATCHMEM *pPVar2;
  BADSPACEBASE *pVar3;
  short sVar5;
  long lVar4;
  byte *saved_SP;
  undefined *in_USP;
  byte in_stack_00000000;
  
  pPVar2 = PatchMemoryVars;
  _gemdos_sp = &stack0x00000000;
  sVar5 = 6;
  saved_SP = (byte *)register0x0000003c;
  if ((in_stack_00000000 & 0x20) == 0) {
    sVar5 = 0;
    saved_SP = in_USP;
  }
  if (*(short *)(saved_SP + sVar5) == GEMDOS_Dsetdrv) {
    *(ushort *)(saved_SP + sVar5 + 2) = *(ushort *)(saved_SP + sVar5 + 2) & 0xf;
    pVar3 = register0x0000003c;
  }
  else if (*(short *)(saved_SP + sVar5) == GEMDOS_Dsetpath) {
    pVar3 = register0x0000003c;
    if (**(char **)(saved_SP + sVar5 + 2) == 'c') {
      return -1;
    }
  }
  else {
    pVar3 = register0x0000003c;
    if ((*(short *)(saved_SP + sVar5) == GEMDOS_Pexec) && (pVar3 = register0x0000003c, PatchMemoryVars->launchFlag != 0)) {
      _gemdos_sp = register0x0000003c;
      if (PatchMemoryVars->launchFlag == 2) {
        PatchMemoryVars->launchFlag = 0;
        *(long *)((int)_gemdos_sp + 0x12) = pPVar2->field9_0x18;
        *(long *)((int)_gemdos_sp + 0xe) = pPVar2->field8_0x14;
        *(long *)((int)_gemdos_sp + 10) = pPVar2->field7_0x10;
        *(undefined4 *)((int)_gemdos_sp + 6) = *(undefined4 *)&pPVar2->field6_0xe;
        *(short *)((int)_gemdos_sp + 4) = pPVar2->field5_0xc;
        *(undefined4 *)_gemdos_sp = *(undefined4 *)&pPVar2->field3_0x8;
        *(short *)((int)_gemdos_sp + -2) = pPVar2->pexec_mode;
        pVar3 = (BADSPACEBASE *)((int)_gemdos_sp + -2);
      }
      else {
        PatchMemoryVars->launchFlag = 0;
                    // WARNING: Load size is inaccurate
        pPVar2->pexec_mode = *_gemdos_sp;
        uVar1 = *(undefined2 *)((int)(undefined4 *)((int)_gemdos_sp + 2) + 2);
        pPVar2->field3_0x8 = *(undefined2 *)(undefined4 *)((int)_gemdos_sp + 2);
        pPVar2->field4_0xa = uVar1;
        pPVar2->field5_0xc = *(short *)((int)_gemdos_sp + 6);
        *(undefined4 *)&pPVar2->field6_0xe = *(undefined4 *)((int)_gemdos_sp + 8);
        pPVar2->field7_0x10 = *(long *)((int)_gemdos_sp + 0xc);
        pPVar2->field8_0x14 = *(long *)((int)_gemdos_sp + 0x10);
        pPVar2->field9_0x18 = *(long *)((int)_gemdos_sp + 0x14);
        *(undefined4 *)((int)_gemdos_sp + 0x14) = 0;
        *(char **)((int)_gemdos_sp + 0x10) = s__00fa7200;
        *(undefined4 *)((int)_gemdos_sp + 0xc) = 0;
        *(undefined2 *)((int)_gemdos_sp + 10) = 5;
        *(undefined2 *)((int)_gemdos_sp + 8) = 0x4b;
        *(code **)((int)_gemdos_sp + 4) = PATCH_NEW_PEXEC;
        *(short *)((int)_gemdos_sp + 2) = pPVar2->pexec_mode;
        pVar3 = (BADSPACEBASE *)((int)_gemdos_sp + 2);
      }
    }
  }
  _gemdos_sp = pVar3;
                    // WARNING: Could not recover jumptable at 0x00fa01e6. Too many branches
                    // WARNING: Treating indirect jump as call
  lVar4 = (*(code *)PatchMemoryVars->saved_functionPtr)();
  return lVar4;
}



// WARNING: Control flow encountered unimplemented instructions

void PATCH_NEW_PEXEC(BASEPAGE *basepage)

{
  basepage->p_tbase = app_launcher_app;
  (*(code *)&trap_gemdos)(0x4b,4,basepage,basepage,0);
                    // WARNING: Unimplemented instruction - Truncating control flow here
  halt_unimplemented();
}



// WARNING: Control flow encountered unimplemented instructions

void app_launcher_app(BASEPAGE *basepage)

{
  short sVar2;
  int iVar1;
  
  (*(code *)&trap_gemdos)(0x4a,0,basepage,0x200);
  *(undefined2 *)(basepage[1].p_cmdlin + 0x7e) = 4;
  *(undefined4 *)(basepage[1].p_cmdlin + 0x7a) = 0xfa0238;
  sVar2 = (*(code *)&trap_xbios)();
  if (sVar2 != 2) {
    *(undefined2 *)(basepage[1].p_cmdlin + 0x7e) = 1;
    *(undefined4 *)(basepage[1].p_cmdlin + 0x7a) = 0xffffffff;
    *(undefined4 *)(basepage[1].p_cmdlin + 0x76) = 0xffffffff;
    *(undefined2 *)(basepage[1].p_cmdlin + 0x74) = 5;
    *(undefined4 *)(basepage[1].p_cmdlin + 0x70) = 0xfa0256;
    (*(code *)&trap_xbios)();
  }
  *(undefined4 *)(basepage[1].p_cmdlin + 0x7c) = 0;
  *(undefined4 *)(basepage[1].p_cmdlin + 0x78) = 0;
  *(undefined4 *)(basepage[1].p_cmdlin + 0x74) = 0;
  *(undefined2 *)(basepage[1].p_cmdlin + 0x72) = 5;
  *(undefined2 *)(basepage[1].p_cmdlin + 0x70) = 0x4b;
  *(undefined4 *)(basepage[1].p_cmdlin + 0x6c) = 0xfa026a;
  iVar1 = (*(code *)&trap_gemdos)();
  *(code **)(iVar1 + 8) = CA_RUN;
  *(undefined4 *)(basepage[1].p_cmdlin + 0x7c) = 0;
  *(int *)(basepage[1].p_cmdlin + 0x78) = iVar1;
  *(int *)(basepage[1].p_cmdlin + 0x74) = iVar1;
  *(undefined2 *)(basepage[1].p_cmdlin + 0x72) = 4;
  *(undefined2 *)(basepage[1].p_cmdlin + 0x70) = 0x4b;
  *(undefined4 *)(basepage[1].p_cmdlin + 0x6c) = 0xfa0288;
  (*(code *)&trap_gemdos)();
  PatchMemoryVars->launchFlag = 2;
  *(char **)(basepage[1].p_cmdlin + 0x7c) = s__00fa7200;
  *(char **)(basepage[1].p_cmdlin + 0x78) = s__00fa7200;
  *(char **)(basepage[1].p_cmdlin + 0x74) = s__00fa7200;
  *(undefined2 *)(basepage[1].p_cmdlin + 0x72) = 5;
  *(undefined2 *)(basepage[1].p_cmdlin + 0x70) = 0x4b;
  *(undefined4 *)(basepage[1].p_cmdlin + 0x6c) = 0xfa02b4;
  (*(code *)&trap_gemdos)();
                    // WARNING: Unimplemented instruction - Truncating control flow here
  halt_unimplemented();
}



void memmove_up(long *src,long *dst,short lines)

{
  short lineCount;
  long *plVar1;
  long *plVar2;
  
  lineCount = lines + -1;
  if (src == (long *)0x0) {
    do {
      *dst = 0;
      dst[1] = 0;
      dst[2] = 0;
      dst[3] = 0;
      dst[4] = 0;
      dst[5] = 0;
      dst[6] = 0;
      dst[7] = 0;
      dst[8] = 0;
      dst[9] = 0;
      dst[10] = 0;
      dst[0xb] = 0;
      dst[0xc] = 0;
      dst[0xd] = 0;
      dst[0xe] = 0;
      dst[0xf] = 0;
      dst[0x10] = 0;
      dst[0x11] = 0;
      plVar1 = dst + 0x13;
      dst[0x12] = 0;
      dst = dst + 0x14;
      *plVar1 = 0;
      if (false) {
        return;
      }
      lineCount = lineCount + -1;
    } while (lineCount != -1);
    return;
  }
  do {
    *dst = *src;
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
    dst[4] = src[4];
    dst[5] = src[5];
    dst[6] = src[6];
    dst[7] = src[7];
    dst[8] = src[8];
    dst[9] = src[9];
    dst[10] = src[10];
    dst[0xb] = src[0xb];
    dst[0xc] = src[0xc];
    dst[0xd] = src[0xd];
    dst[0xe] = src[0xe];
    dst[0xf] = src[0xf];
    dst[0x10] = src[0x10];
    dst[0x11] = src[0x11];
    plVar1 = src + 0x13;
    plVar2 = dst + 0x13;
    dst[0x12] = src[0x12];
    src = src + 0x14;
    dst = dst + 0x14;
    *plVar2 = *plVar1;
    if (false) {
      return;
    }
    lineCount = lineCount + -1;
  } while (lineCount != -1);
  return;
}



void memmove_down(long *src,long *dst,short lines)

{
  short lineCount;
  long *plVar1;
  
  lineCount = lines + -1;
  if (src == (long *)0x0) {
    do {
      *dst = 0;
      dst[1] = 0;
      dst[2] = 0;
      dst[3] = 0;
      dst[4] = 0;
      dst[5] = 0;
      dst[6] = 0;
      dst[7] = 0;
      dst[8] = 0;
      dst[9] = 0;
      dst[10] = 0;
      dst[0xb] = 0;
      dst[0xc] = 0;
      dst[0xd] = 0;
      dst[0xe] = 0;
      dst[0xf] = 0;
      dst[0x10] = 0;
      dst[0x11] = 0;
      plVar1 = dst + 0x13;
      dst[0x12] = 0;
      dst = dst + 0x14;
      *plVar1 = 0;
      if (false) {
        return;
      }
      lineCount = lineCount + -1;
    } while (lineCount != -1);
    return;
  }
  do {
    dst[-1] = src[-1];
    dst[-2] = src[-2];
    dst[-3] = src[-3];
    dst[-4] = src[-4];
    dst[-5] = src[-5];
    dst[-6] = src[-6];
    dst[-7] = src[-7];
    dst[-8] = src[-8];
    dst[-9] = src[-9];
    dst[-10] = src[-10];
    dst[-0xb] = src[-0xb];
    dst[-0xc] = src[-0xc];
    dst[-0xd] = src[-0xd];
    dst[-0xe] = src[-0xe];
    dst[-0xf] = src[-0xf];
    dst[-0x10] = src[-0x10];
    dst[-0x11] = src[-0x11];
    dst[-0x12] = src[-0x12];
    dst[-0x13] = src[-0x13];
    src = src + -0x14;
    dst = dst + -0x14;
    *dst = *src;
    if (false) {
      return;
    }
    lineCount = lineCount + -1;
  } while (lineCount != -1);
  return;
}



void memcpy(byte *src,byte *dst,long len)

{
  ushort uVar1;
  
  do {
    *dst = *src;
    if (false) {
      return;
    }
    uVar1 = (short)len - 1;
    len = (long)uVar1;
    src = src + 1;
    dst = dst + 1;
  } while (uVar1 != 0xffff);
  return;
}



long xbios(short code,...)

{
  long lVar1;
  void *in_stack_00000000;
  
  _trap_sp = in_stack_00000000;
  lVar1 = (*(code *)&trap_xbios)();
  return lVar1;
}



long xbios_from_IRQ(short code,...)

{
  long lVar1;
  void *in_stack_00000000;
  
  __xbios_sp_ = in_stack_00000000;
  lVar1 = (*(code *)&trap_xbios)();
  return lVar1;
}



long bios(short code,...)

{
  long lVar1;
  void *in_stack_00000000;
  
  _trap_sp = in_stack_00000000;
  lVar1 = (*(code *)&trap_bios)();
  return lVar1;
}



long gemdos(short code,...)

{
  long lVar1;
  void *in_stack_00000000;
  
  _trap_sp = in_stack_00000000;
  lVar1 = (*(code *)&trap_gemdos)();
  return lVar1;
}



long ldivs(long a,long b)

{
  uint uVar1;
  uint uVar2;
  char cVar3;
  
  uVar2 = 0;
  cVar3 = b < 0;
  if (b == 0) {
    _ldivs_err_val = -0x80000000;
    uVar2 = -0x80000000 % 0 << 0x10 | -0x80000000 / 0 & 0xffffU;
  }
  else {
    if ((bool)cVar3) {
      b = -b;
    }
    if (a < 0) {
      a = -a;
      cVar3 = cVar3 + '\x01';
    }
    if (b <= a) {
      if (b == a) {
        uVar2 = 1;
        a = 0;
      }
      else if (a < 0x10000) {
        uVar2 = (uint)a / (b & 0xffffU) & 0xffff;
        a = (long)(short)((uint)a % (b & 0xffffU));
      }
      else {
        uVar1 = 1;
        for (; (uint)b <= (uint)a; b = b << 1) {
          uVar1 = uVar1 << 1;
        }
        for (; uVar1 != 0; uVar1 = uVar1 >> 1) {
          if ((uint)b <= (uint)a) {
            uVar2 = uVar2 | uVar1;
            a = a - b;
          }
          b = (uint)b >> 1;
        }
      }
    }
    _ldivs_err_val = a;
    if (cVar3 == '\x01') {
      _ldivs_err_val = -a;
      uVar2 = -uVar2;
    }
  }
  return uVar2;
}



void _crystal(void)

{
  pblock[0] = contrl_ptr;
  (*(code *)0x88)();
  return;
}



void i_ptr2(void *param_1)

{
  *(void **)(contrl_ptr + 7) = param_1;
  return;
}



void i_ptr2(void *param_1)

{
  *(void **)(contrl_ptr + 9) = param_1;
  return;
}



long device_send_byte(DEVICE dev,char ch)

{
  void *saveSSP;
  long ret;
  
  if (dev == AUX) {
    saveSSP = gemdos(0x20,(void *)0x0);
    ret = rs232_direct_send_byte((short)ch);
    gemdos(0x20,saveSSP);
  }
  else {
    ret = bios(3,dev,(short)ch);
  }
  return ret;
}



long device_has_data(DEVICE dev)

{
  void *saveSSP;
  long hasData;
  
  if (VT100Vars->transmissionActiveFlag == NO) {
    if (dev == AUX) {
      saveSSP = gemdos(0x20,(void *)0x0);
      hasData = rs232rx_has_data();
      gemdos(0x20,saveSSP);
    }
    else {
      hasData = bios(1,dev);
    }
  }
  else {
    hasData = bios(1,CON);
    if (hasData != 0) {
      hasData = bios(2,CON);
      if (hasData == 0x520000) {
        VT100Vars->transmissionActiveFlag = NO;
      }
    }
    hasData = 0;
  }
  return hasData;
}



long device_get_byte(DEVICE dev)

{
  undefined2 extraout_D0u;
  void *saveSSP;
  short sVar1;
  long ch;
  
  if (dev == AUX) {
    saveSSP = gemdos(0x20,(void *)0x0);
    sVar1 = rs232_direct_get_byte();
    ch = CONCAT22(extraout_D0u,sVar1);
    gemdos(0x20,saveSSP);
  }
  else {
    ch = bios(2,dev);
  }
  return ch;
}



void VT52_send_esc_A_cursor_up(void)

{
  print_string("\x1bA");
  return;
}



void VT52_send_esc_B_cursor_down(void)

{
  print_string("\x1bB");
  return;
}



void VT52_send_esc_C_cursor_right(void)

{
  print_string("\x1bC");
  return;
}



void VT52_send_esc_D_cursor_left(void)

{
  print_string("\x1bD");
  return;
}



void VT52_send_esc_E_clear_screen(void)

{
  print_string("\x1bE");
  return;
}



void VT52_send_esc_H_home(void)

{
  print_string("\x1bH");
  return;
}



void VT52_send_esc_K_erase_to_end_of_line(void)

{
  print_string("\x1bK");
  return;
}



void VT52_send_esc_Y_direct_cursor_address(short x,short y)

{
  print_string("\x1bY");
  device_send_byte(CON,(char)x);
  device_send_byte(CON,(char)y);
  return;
}



void VT52_send_esc_j_save_cursor_position(void)

{
  print_string("\x1bj");
  return;
}



void VT52_send_esc_k_restore_cursor_position(void)

{
  print_string("\x1bk");
  return;
}



void VT52_send_esc_p_reverse_video(void)

{
  print_string("\x1bp");
  return;
}



void VT52_send_esc_p_reverse_video(void)

{
  print_string("\x1bq");
  return;
}



void VT52_send_esc_f_cursor_off(void)

{
  VT52_send_esc_j_save_cursor_position();
  print_string("\x1bf");
  return;
}



void VT52_send_esc_e_cursor_on(void)

{
  VT52_send_esc_k_restore_cursor_position();
  print_string("\x1be");
  return;
}



void set_maxline_25(void)

{
  VT100Vars->saveMaxLine = VT100Vars->maxLine;
  VT100Vars->maxLine = 25;
  LINEA_set_max_cursor_line();
  return;
}



void reset_maxline(void)

{
  VT52_send_esc_e_cursor_on();
  VT100Vars->maxLine = VT100Vars->saveMaxLine;
  LINEA_set_max_cursor_line();
  return;
}



void erase_status_line(void)

{
  set_maxline_25();
  VT52_send_esc_f_cursor_off();
  v_curaddress(VT100Vars->vdi_vhandle,25,1);
  VT52_send_esc_K_erase_to_end_of_line();
  reset_maxline();
  return;
}



void print_online_status_and_time(void)

{
  print_online_status();
  print_time();
  return;
}



void LINEA_get_cursor_position(void)

{
                    // X-Position of cursor
  VT100Vars->cursorColumn = VT100Vars->linea[-1].skewmask + 1;
                    // Y-Position of cursor
  VT100Vars->cursorLine = VT100Vars->linea[-1].weight + 1;
  return;
}



void LINEA_set_max_cursor_line(void)

{
                    // maximum line for cursor
  VT100Vars->linea[-1].delx = VT100Vars->maxLine + -1;
  return;
}



void LINEA_set_monospace_font(void)

{
  VT100_CHARACTER_SET character_set;
  
  if (VT100Vars->vt100_character_set_g0_selected == NO) {
    character_set = VT100Vars->vt100_character_set_g1;
  }
  else {
    character_set = VT100Vars->vt100_character_set_g0;
  }
                    // Addr. of monospace font data
  *(byte **)&VT100Vars->linea[-1].l_off = VT100Vars->font_base_table[(short)VT100Vars->vt100_font][(short)character_set];
  return;
}



byte read_byte(byte *addr)

{
  return *addr;
}



void write_byte(byte *addr,byte val)

{
  *addr = val;
  return;
}



// WARNING: Globals starting with '_' overlap smaller symbols at the same address

void RS232_Busy_IRQ(short param)

{
  byte status;
  
  if (VT100Vars->scrollMode != SCROLL_MODE_ACTIVE) {
    if (VT100Vars->RS232_IRQ_count == 0) {
      VT100Vars->RS232_IRQ_count = VT100Vars->RS232_IRQ_count + 1;
      status = read_byte(&MFP_TRANSMITTER_STATUS);
      write_byte(&MFP_TRANSMITTER_STATUS,status | 8);
    }
    else if (((VT100Vars->RS232_IRQ_count == 12) && (VT100Vars->scrollMode == SCROLL_MODE_STOP)) || ((VT100Vars->RS232_IRQ_count == 175 && (VT100Vars->scrollMode == SCROLL_MODE_STOP_FOR_BREAK)))) {
      VT100Vars->RS232_IRQ_count = 0;
      VT100Vars->scrollMode = SCROLL_MODE_ACTIVE;
      _savptr = _savptr + -0x2e;
      xbios_from_IRQ(0x1d,0xef);
      _savptr = _savptr + 0x2e;
      status = read_byte(&MFP_TRANSMITTER_STATUS);
      write_byte(&MFP_TRANSMITTER_STATUS,status & 0xf7);
    }
    else {
      VT100Vars->RS232_IRQ_count = VT100Vars->RS232_IRQ_count + 1;
    }
  }
  VT100Vars->timeRedrawCounter = VT100Vars->timeRedrawCounter - 1;
  (*(code *)VT100Vars->rs232BusyIRQ)(param);
  return;
}



void sub_open_vwk(void)

{
  short handle;
  
  handle = 1;
  VT100Vars->vdi_vhandle = 0;
  while ((VT100Vars->vdi_vhandle < 2 && (handle < 16))) {
    handle = handle + 1;
    VT100Vars->vdi_vhandle = handle;
    v_opnvwk(VT100Vars->work_in,&VT100Vars->vdi_vhandle,VT100Vars->work_out);
  }
  return;
}



void main(void)

{
  LINEA *linea;
  short color3;
  short color15;
  long rez;
  byte bVar1;
  byte *rs232_buffer;
  void *ptr;
  short color0;
  int16_t *piVar2;
  int16_t *piVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  int16_t reset;
  int16_t vdi_attr [10];
  int16_t height;
  
  VT100Vars = (VT100VarStruct *)gemdos(0x48,0x988);
  if ((VT100Vars != (VT100VarStruct *)0x0) && (contrl_ptr = (short *)gemdos(0x48,0x418), contrl_ptr != (short *)0x0)) {
    intin_ptr = contrl_ptr + 0xc;
    ptsin_ptr = contrl_ptr + 0x8c;
    intout_ptr = contrl_ptr + 0x10c;
    ptsout_ptr = contrl_ptr + 0x18c;
    VT100Vars->vdiOpenFlag = 0;
    for (color0 = 0; color0 < 10; color0 = color0 + 1) {
      VT100Vars->work_in[color0] = 1;
    }
    VT100Vars->work_in[10] = 2;
    if (PatchMemoryVars == (PATCHMEM *)0x0) {
      sub_open_vwk();
    }
    else if (PatchMemoryVars->launch_via_init_Flag == 0) {
      sub_open_vwk();
    }
    else {
      VT100Vars->vdiOpenFlag = 1;
      v_opnwk(VT100Vars->work_in,&VT100Vars->vdi_handle,VT100Vars->work_out);
      VT100Vars->vdi_vhandle = VT100Vars->vdi_handle;
      v_opnvwk(VT100Vars->work_in,&VT100Vars->vdi_vhandle,VT100Vars->work_out);
    }
    VT100Vars->width = VT100Vars->work_out[0];
    VT100Vars->height = VT100Vars->work_out[1];
    VT100Vars->font8_0_single_width_single_height[0] = FONT_8_ASCII;
    VT100Vars->font8_0_single_width_single_height[1] = FONT_8_ASCII;
    VT100Vars->font8_0_single_width_single_height[2] = FONT_8_GRAPHICS_AND_LINE;
    VT100Vars->font8_0_single_width_single_height[3] = FONT_8_ASCII;
    VT100Vars->font8_0_single_width_single_height[4] = FONT_8_GRAPHICS_AND_LINE;
    VT100Vars->font16_0_single_width_single_height[0] = FONT_16_ASCII;
    VT100Vars->font16_0_single_width_single_height[1] = FONT_16_ASCII;
    VT100Vars->font16_0_single_width_single_height[2] = FONT_16_GRAPHICS_AND_LINE;
    VT100Vars->font16_0_single_width_single_height[3] = FONT_16_ASCII;
    VT100Vars->font16_0_single_width_single_height[4] = FONT_16_GRAPHICS_AND_LINE;
    rs232_buffer = (byte *)gemdos(0x48,0x6000);
    VT100Vars->font16_double_width_single_height_ASCII = rs232_buffer;
    if (VT100Vars->font16_double_width_single_height_ASCII != (byte *)0x0) {
      VT100Vars->font16_double_width_single_height_GRAPHICS = VT100Vars->font16_double_width_single_height_ASCII + 0x1000;
      VT100Vars->font16_double_width_top_half_GRAPHICS = VT100Vars->font16_double_width_single_height_GRAPHICS + 0x1000;
      VT100Vars->font16_double_width_top_half_ASCII = VT100Vars->font16_double_width_top_half_GRAPHICS + 0x1000;
      VT100Vars->font16_double_width_bottom_half_GRAPHICS = VT100Vars->font16_double_width_top_half_ASCII + 0x1000;
      VT100Vars->font16_double_width_bottom_half_ASCII = VT100Vars->font16_double_width_bottom_half_GRAPHICS + 0x1000;
      rs232_buffer = (byte *)gemdos(0x48,0x3000);
      VT100Vars->font8_double_width_single_height_ASCII = rs232_buffer;
      if (VT100Vars->font8_double_width_single_height_ASCII != (byte *)0x0) {
        VT100Vars->font8_double_width_single_height_GRAPHICS = VT100Vars->font8_double_width_single_height_ASCII + 0x800;
        VT100Vars->font8_double_width_top_half_ASCII = VT100Vars->font8_double_width_single_height_GRAPHICS + 0x800;
        VT100Vars->font8_double_width_top_half_GRAPHICS = VT100Vars->font8_double_width_top_half_ASCII + 0x800;
        VT100Vars->font8_double_width_bottom_half_ASCII = VT100Vars->font8_double_width_top_half_GRAPHICS + 0x800;
        VT100Vars->font8_double_width_bottom_half_GRAPHICS = VT100Vars->font8_double_width_bottom_half_ASCII + 0x800;
        font_convert_double_width(FONT_16_ASCII,VT100Vars->font16_double_width_single_height_ASCII,16);
        font_convert_double_width(FONT_16_GRAPHICS_AND_LINE,VT100Vars->font16_double_width_single_height_GRAPHICS,16);
        font_convert_double_height
                  ((long *)VT100Vars->font16_double_width_single_height_ASCII,(long *)VT100Vars->font16_double_width_top_half_ASCII,(long *)VT100Vars->font16_double_width_bottom_half_ASCII,16);
        font_convert_double_height
                  ((long *)VT100Vars->font16_double_width_single_height_GRAPHICS,(long *)VT100Vars->font16_double_width_top_half_GRAPHICS,(long *)VT100Vars->font16_double_width_bottom_half_GRAPHICS,16
                  );
        font_convert_double_width(FONT_8_ASCII,VT100Vars->font8_double_width_single_height_ASCII,8);
        font_convert_double_width(FONT_8_GRAPHICS_AND_LINE,VT100Vars->font8_double_width_single_height_GRAPHICS,8);
        font_convert_double_height
                  ((long *)VT100Vars->font8_double_width_single_height_ASCII,(long *)VT100Vars->font8_double_width_top_half_ASCII,(long *)VT100Vars->font8_double_width_bottom_half_ASCII,8);
        font_convert_double_height
                  ((long *)VT100Vars->font8_double_width_single_height_GRAPHICS,(long *)VT100Vars->font8_double_width_top_half_GRAPHICS,(long *)VT100Vars->font8_double_width_bottom_half_GRAPHICS,8);
        rs232_buffer = VT100Vars->font16_double_width_single_height_ASCII;
        VT100Vars->font16_1_double_width_single_height[3] = rs232_buffer;
        VT100Vars->font16_1_double_width_single_height[1] = rs232_buffer;
        VT100Vars->font16_1_double_width_single_height[0] = rs232_buffer;
        rs232_buffer = VT100Vars->font16_double_width_single_height_GRAPHICS;
        VT100Vars->font16_1_double_width_single_height[4] = rs232_buffer;
        VT100Vars->font16_1_double_width_single_height[2] = rs232_buffer;
        rs232_buffer = VT100Vars->font16_double_width_top_half_ASCII;
        VT100Vars->font16_2_double_height_top_half[3] = rs232_buffer;
        VT100Vars->font16_2_double_height_top_half[1] = rs232_buffer;
        VT100Vars->font16_2_double_height_top_half[0] = rs232_buffer;
        rs232_buffer = VT100Vars->font16_double_width_top_half_GRAPHICS;
        VT100Vars->font16_2_double_height_top_half[4] = rs232_buffer;
        VT100Vars->font16_2_double_height_top_half[2] = rs232_buffer;
        rs232_buffer = VT100Vars->font16_double_width_bottom_half_ASCII;
        VT100Vars->font16_3_double_height_bottom_half[3] = rs232_buffer;
        VT100Vars->font16_3_double_height_bottom_half[1] = rs232_buffer;
        VT100Vars->font16_3_double_height_bottom_half[0] = rs232_buffer;
        rs232_buffer = VT100Vars->font16_double_width_bottom_half_GRAPHICS;
        VT100Vars->font16_3_double_height_bottom_half[4] = rs232_buffer;
        VT100Vars->font16_3_double_height_bottom_half[2] = rs232_buffer;
        rs232_buffer = VT100Vars->font8_double_width_single_height_ASCII;
        VT100Vars->font8_1_double_width_single_height[3] = rs232_buffer;
        VT100Vars->font8_1_double_width_single_height[1] = rs232_buffer;
        VT100Vars->font8_1_double_width_single_height[0] = rs232_buffer;
        rs232_buffer = VT100Vars->font8_double_width_single_height_GRAPHICS;
        VT100Vars->font8_1_double_width_single_height[4] = rs232_buffer;
        VT100Vars->font8_1_double_width_single_height[2] = rs232_buffer;
        rs232_buffer = VT100Vars->font8_double_width_top_half_ASCII;
        VT100Vars->font8_2_double_height_top_half[3] = rs232_buffer;
        VT100Vars->font8_2_double_height_top_half[1] = rs232_buffer;
        VT100Vars->font8_2_double_height_top_half[0] = rs232_buffer;
        rs232_buffer = VT100Vars->font8_double_width_top_half_GRAPHICS;
        VT100Vars->font8_2_double_height_top_half[4] = rs232_buffer;
        VT100Vars->font8_2_double_height_top_half[2] = rs232_buffer;
        rs232_buffer = VT100Vars->font8_double_width_bottom_half_ASCII;
        VT100Vars->font8_3_double_height_bottom_half[3] = rs232_buffer;
        VT100Vars->font8_3_double_height_bottom_half[1] = rs232_buffer;
        VT100Vars->font8_3_double_height_bottom_half[0] = rs232_buffer;
        rs232_buffer = VT100Vars->font8_double_width_bottom_half_GRAPHICS;
        VT100Vars->font8_3_double_height_bottom_half[4] = rs232_buffer;
        VT100Vars->font8_3_double_height_bottom_half[2] = rs232_buffer;
        VT100Vars->font_base_8[0] = VT100Vars->font8_0_single_width_single_height;
        VT100Vars->font_base_8[1] = VT100Vars->font8_1_double_width_single_height;
        VT100Vars->font_base_8[2] = VT100Vars->font8_2_double_height_top_half;
        VT100Vars->font_base_8[3] = VT100Vars->font8_3_double_height_bottom_half;
        VT100Vars->font_base_16[0] = VT100Vars->font16_0_single_width_single_height;
        VT100Vars->font_base_16[1] = VT100Vars->font16_1_double_width_single_height;
        VT100Vars->font_base_16[2] = VT100Vars->font16_2_double_height_top_half;
        VT100Vars->font_base_16[3] = VT100Vars->font16_3_double_height_bottom_half;
        linea = LINEA_Initialization((FONT_HDR **)&VT100Vars->fontHeader);
        VT100Vars->linea = linea;
        VT100Vars->printWithEsc = NO;
        VT100Vars->work_in[1] = 0;
        VT100Vars->work_in[0] = 0;
        VT100Vars->work_in[2] = VT100Vars->width;
        VT100Vars->work_in[3] = VT100Vars->height;
        vs_clip(VT100Vars->vdi_vhandle,1,VT100Vars->work_in);
        v_hide_c(VT100Vars->vdi_vhandle);
        v_enter_cur(VT100Vars->vdi_vhandle);
        color0 = xbios(7,0,0);
        color3 = xbios(7,3,0x777);
        color15 = xbios(7,15,0x777);
        vqt_attributes(VT100Vars->vdi_vhandle,vdi_attr);
        VT100Vars->character_width = vdi_attr[6];
        VT100Vars->character_height = vdi_attr[7];
        VT100Vars->character_cell_width = vdi_attr[8];
        VT100Vars->character_cell_height = vdi_attr[9];
        height = 6;
        if (8 < VT100Vars->character_height) {
          height = 13;
        }
        vst_height(VT100Vars->vdi_vhandle,height,&VT100Vars->character_width,&VT100Vars->character_height,&VT100Vars->character_cell_width,&VT100Vars->character_cell_height);
        VT100Vars->linea_v_cel_my = VT100Vars->linea[-1].delx;
        VT100Vars->linea_v_cel_wr = VT100Vars->linea[-1].dely;
        piVar3 = &VT100Vars->linea[-1].destx;
        VT100Vars->linea_v_cel_ht = *piVar3;
        piVar2 = &VT100Vars->linea[-1].l_off;
        VT100Vars->linea_v_fnt_ad = *(void **)piVar2;
        if (VT100Vars->character_height < 9) {
          *(byte **)piVar2 = FONT_8_ASCII;
          *piVar3 = 8;
          VT100Vars->font_base_table = VT100Vars->font_base_8;
        }
        else {
          *(byte **)piVar2 = FONT_16_ASCII;
          *piVar3 = 16;
          VT100Vars->font_base_table = VT100Vars->font_base_16;
        }
        VT100Vars->linea[-1].delx = 23;
        VT100Vars->linea[-1].dely = 0x500;
        rez = xbios(4);
        print_string("\x1bc");
        device_send_byte(CON,'\0');
        print_string("\x1bb");
        if ((short)rez == 0) {
          device_send_byte(CON,15);
        }
        else {
          device_send_byte(CON,3);
        }
        ptr = gemdos(0x48,0x7f00);
        VT100Vars->screenMem = (uchar *)((int)ptr + 0x200U & 0xfffffe00);
        if (VT100Vars->screenMem != (uchar *)0x0) {
          ptr = bios(5,0x100,-1);
          VT100Vars->rs232BusyIRQ = ptr;
          bios(5,0x100,RS232_Busy_IRQ);
          ptr = gemdos(0x20,(void *)0x0);
          uVar4 = (undefined2)((uint)VT100Vars >> 0x10);
          uVar5 = SUB42(VT100Vars,0);
          bVar1 = read_byte(&conterm);
          *(byte *)(CONCAT22(uVar4,uVar5) + 0x985) = bVar1;
          VT100Vars->save_nflops = _nflops;
          gemdos(0x20,ptr);
          (VT100Vars->rs232rx).size = 0x100;
          (VT100Vars->rs232rx).head = 0;
          (VT100Vars->rs232rx).tail = 0;
          (VT100Vars->rs232rx).low = 0x20;
          (VT100Vars->rs232rx).high = 0xe0;
          VT100Vars->rs232rx_rcv = 0;
          VT100Vars->rs232rx_wr5 = 0;
          VT100Vars->rs232rx_highwater = 0;
          VT100Vars->rs232rx_xoff = 0;
          VT100Vars->rs232rx_ctr = 1;
          VT100Vars->rs232rx_xonoffc = 0;
          (VT100Vars->rs232tx).size = 0x100;
          (VT100Vars->rs232tx).head = 0;
          (VT100Vars->rs232tx).tail = 0;
          (VT100Vars->rs232tx).low = 0x20;
          (VT100Vars->rs232tx).high = 0xe0;
          rs232_buffer = (byte *)gemdos(0x48,0x200);
          if (rs232_buffer != (byte *)0x0) {
            (VT100Vars->rs232rx).buf = rs232_buffer;
            (VT100Vars->rs232tx).buf = rs232_buffer + 0x100;
            ptr = gemdos(0x20,(void *)0x0);
            VT100Vars->rs232_rcv_buffer_error_irq = rs232_receiver_buffer_error_irq;
            VT100Vars->rs232_transmit_buffer_error_irq = rs232_transmit_buffer_error_irq;
            rs232_setup_irqs();
            gemdos(0x20,ptr);
                    //  
            load_settings();
            print_string("  Atari ST Terminal Emulator\r\n");
            print_string("       Dec VT100 Version\r\n");
            print_string("Copyright 1985,1986 Atari Corp.\r\n");
            print_string("      All rights reserved\r\n");
            print_string("          Version 1.8\r\n");
            terminal_keyboard_loop();
                    //  
            ptr = gemdos(0x20,(void *)0x0);
            xbios(0xd,12,VT100Vars->rs232_rcv_buffer_error_irq);
            xbios(0xd,10,VT100Vars->rs232_transmit_buffer_error_irq);
            gemdos(0x20,ptr);
            gemdos(0x49,rs232_buffer);
            ptr = gemdos(0x20,(void *)0x0);
            write_byte(&conterm,VT100Vars->save_conterm);
            gemdos(0x20,ptr);
            bios(5,0x100,VT100Vars->rs232BusyIRQ);
            erase_status_line();
            VT100Vars->linea[-1].delx = VT100Vars->linea_v_cel_my;
            VT100Vars->linea[-1].dely = VT100Vars->linea_v_cel_wr;
            VT100Vars->linea[-1].destx = VT100Vars->linea_v_cel_ht;
            *(void **)&VT100Vars->linea[-1].l_off = VT100Vars->linea_v_fnt_ad;
            VT52_send_esc_E_clear_screen();
            xbios(7,0,color0);
            xbios(7,3,color3);
            xbios(7,15,color15);
            gemdos(0x49,VT100Vars->screenMem);
            gemdos(0x49,VT100Vars->font8_double_width_single_height_ASCII);
            rs232_buffer = VT100Vars->font16_double_width_single_height_ASCII;
            gemdos(0x49,rs232_buffer);
            reset = (int16_t)rs232_buffer;
            v_eeol(VT100Vars->vdi_vhandle);
            v_show_c(VT100Vars->vdi_vhandle,reset);
            v_clswk(VT100Vars->vdi_vhandle);
            if (VT100Vars->vdiOpenFlag != 0) {
              v_clswk(VT100Vars->vdi_handle);
            }
            gemdos(0x49,VT100Vars);
            gemdos(0x49,contrl_ptr);
          }
        }
      }
    }
  }
  return;
}



void load_settings(void)

{
  short sVar2;
  ushort uVar3;
  void *saveSSP;
  byte bVar4;
  long lVar1;
  SETTINGS buf;
  ushort fhandle;
  short local_8;
  short i;
  VT100VarStruct *vars;
  
  vars = VT100Vars;
  if (PatchMemoryVars == (PATCHMEM *)0x0) {
    fhandle = gemdos(0x3d,"ST_TERM.OPT",0);
  }
  else if (VT100Vars->save_nflops != 0) {
    sVar2 = gemdos(0x19);
    uVar3 = gemdos(0xe,sVar2);
    if ((uVar3 & 4) != 0) {
      gemdos(0xe,2);
    }
    gemdos(0x3b,"\\");
    fhandle = gemdos(0x3d,"ST_TERM.OPT",0);
    if (0x7fff < fhandle) {
      gemdos(0xe,0);
      gemdos(0x3b,"\\");
      fhandle = gemdos(0x3d,"ST_TERM.OPT",0);
    }
  }
  if ((vars->save_nflops == 0) || (0x7fff < fhandle)) {
    vars->smoothScrolling = NO;
    vars->autorepeat = YES;
    vars->lightBackground = NO;
    vars->blinkingCursor = YES;
    vars->marginBellOn = NO;
    vars->keyclickOn = YES;
    vars->VT100Mode = YES;
    vars->autoXONOFF = YES;
    vars->englishPound = NO;
    vars->wraparoundOn = NO;
    vars->newlineOn = NO;
    vars->interlaceMode = NO;
    vars->evenParity = NO;
    vars->parityEnabled = NO;
    vars->eightBits = YES;
    vars->powerSwitching = YES;
    vars->baudRate = B9600;
    vars->controlCharactersVisible = NO;
    vars->statusLineEnabled = YES;
    vars->bufferCaptureFlag = NO;
    vars->fastScrolling = YES;
    for (i = 0; i < 20; i = i + 1) {
      vars->answerBackMessage[i] = 0;
    }
    for (i = 0; i < 81; i = i + 1) {
      vars->tabs[i] = 0;
    }
    for (i = 0; i < 9; i = i + 1) {
      vars->tabs[(short)(i << 3) + 9] = 1;
    }
  }
  else {
    gemdos(0x3f,fhandle,0x57a,&buf);
    vars->smoothScrolling = buf.smoothScrolling;
    vars->autorepeat = buf.autorepeat;
    vars->lightBackground = buf.lightBackground;
    vars->blinkingCursor = buf.blinkingCursor;
    vars->marginBellOn = buf.marginBellOn;
    vars->keyclickOn = buf.keyclickOn;
    vars->VT100Mode = buf.VT100Mode;
    vars->autoXONOFF = buf.autoXONOFF;
    vars->englishPound = buf.englishPound;
    vars->wraparoundOn = buf.wraparoundOn;
    vars->newlineOn = buf.newlineOn;
    vars->interlaceMode = buf.interlaceMode;
    vars->evenParity = buf.evenParity;
    vars->parityEnabled = buf.parityEnabled;
    vars->eightBits = buf.eightBits;
    vars->powerSwitching = buf.powerSwitching;
    vars->baudRate = buf.baudRate;
    vars->controlCharactersVisible = buf.controlCharactersVisible;
    vars->statusLineEnabled = buf.statusLineEnabled;
    vars->bufferCaptureFlag = buf.bufferCaptureFlag;
    vars->fastScrolling = buf.fastScrolling;
    for (i = 0; i < 20; i = i + 1) {
      vars->answerBackMessage[i] = buf.answerBackMessage[i];
    }
    for (i = 0; i < 81; i = i + 1) {
      vars->tabs[i] = buf.tabs[i];
    }
    for (local_8 = 0; local_8 < 20; local_8 = local_8 + 1) {
      for (i = 0; i < 64; i = i + 1) {
        vars->fkeyTable[(int)i + (int)(short)(local_8 << 6)] = ARRAY_fffffa41[(int)(&stack0x000000b5 + (int)i + (int)(short)(local_8 << 6))];
      }
    }
    gemdos(0x3e,fhandle);
  }
  if (vars->smoothScrolling == NO) {
    VT100_ResetModes(4);
  }
  else {
    VT100_SetModes(4);
  }
  if (vars->autorepeat == NO) {
    VT100_ResetModes(8);
  }
  else {
    VT100_SetModes(8);
  }
  if (vars->lightBackground == NO) {
    VT100_ResetModes(5);
  }
  else {
    VT100_SetModes(5);
  }
  if (vars->wraparoundOn == NO) {
    VT100_ResetModes(7);
  }
  else {
    VT100_SetModes(7);
  }
  saveSSP = gemdos(0x20,(void *)0x0);
  bVar4 = read_byte(&conterm);
  if (vars->keyclickOn == NO) {
    bVar4 = bVar4 & 6;
  }
  else {
    bVar4 = bVar4 | CONTERM_KEY_CLICK;
  }
  if (vars->marginBellOn == NO) {
    bVar4 = bVar4 & 3;
  }
  else {
    bVar4 = bVar4 | CONTERM_SYSTEM_BELL;
  }
  write_byte(&conterm,bVar4);
  gemdos(0x20,saveSSP);
  lVar1 = xbios(0xf,-1,-1,-1,-1,-1,-1);
  vars->rs232Config = (byte)((uint)lVar1 >> 0x18);
  if (vars->evenParity == NO) {
    vars->rs232Config = vars->rs232Config & 0xfd;
  }
  else {
    vars->rs232Config = vars->rs232Config | 2;
  }
  if (vars->parityEnabled == NO) {
    vars->rs232Config = vars->rs232Config & 0xfb;
  }
  else {
    vars->rs232Config = vars->rs232Config | 4;
  }
  if (vars->eightBits == NO) {
    vars->rs232Config = vars->rs232Config | 0x60;
  }
  else {
    vars->rs232Config = vars->rs232Config & 0x9f;
  }
  xbios(0xf,-1,(ushort)vars->autoXONOFF,(ushort)vars->rs232Config,-1,-1,-1);
  VT100Vars->rs232rx_ctr = vars->autoXONOFF;
  xbios(0x1d,0xe7);
  vars->baudRate = vars->baudRate + B9600;
  set_baudrate();
  vars->marginBellTriggered = YES;
  vars->originMode = NO;
  vars->cursorKeyMode = NO;
  vars->unused_0x6ac = NO;
  vars->state_saved_flag = NO;
  vars->charAttr_bold = NO;
  vars->charAttr_underscore = NO;
  vars->charAttr_blink = NO;
  vars->charAttr_reverse = NO;
  VT52_send_esc_E_clear_screen();
  vars->topLine = 1;
  vars->maxLine = 24;
  vars->bottonLine = 24;
  LINEA_set_max_cursor_line();
  for (i = 0; i < 4; i = i + 1) {
    vars->l1_l2_l3_l4[i] = NO;
  }
  vars->device = AUX;
  vars->vt100_font = VT100_FONT_SINGLE_WIDTH_SINGLE_HEIGHT;
  vars->field48_0x67a = YES;
  vars->transmissionActiveFlag = NO;
  vars->vt100_character_set_g0_selected = YES;
  vars->vt100_character_set_g1 = VT100_CHARACTER_SET_B_USASCII;
  vars->vt100_character_set_g0 = VT100_CHARACTER_SET_B_USASCII;
  vars->vt100_charater_set_current = VT100_CHARACTER_SET_B_USASCII;
  vars->unused_0x838 = NO;
  vars->VT52NumericMode = YES;
  vars->vt100_state = VT100_STATE_ESC;
  vars->escDetected = NO;
  vars->lineClipping = VT100_LINE_CLIPPING_NO;
  vars->scrollMode = SCROLL_MODE_ACTIVE;
  vars->timeRedrawCounter = 24;
  vars->receiveActive = NO;
  vars->resetEmulator = NO;
  vars->lineAtATimePrinting = NO;
  if (vars->fastScrolling == NO) {
    vars->internalFastScrollingFlag = NO;
  }
  else {
    vars->internalFastScrollingFlag = YES;
  }
  if (vars->statusLineEnabled != NO) {
    print_online_status_and_time();
  }
  return;
}



void terminal_keyboard_loop(void)

{
  ushort fhandleR;
  long byteCount;
  long *plVar1;
  short fhandleW;
  short i;
  char screenBuf [32732];
  undefined2 uVar2;
  undefined2 uVar3;
  char bch;
  short local_40a;
  char buf [512];
  byte receiveBuf [512];
  short receiveBufCount;
  byte ch;
  
  VT100Vars->quitTerminal = NO;
  do {
    do {
      byteCount = device_has_data(VT100Vars->device);
      if (byteCount != 0) {
        byteCount = device_get_byte(VT100Vars->device);
        ch = (byte)byteCount & 0x7f;
        if (ch != 0x7f) {
          if ((VT100Vars->receiveActive != NO) && (VT100Vars->bufferCaptureFlag != NO)) {
            receiveBuf[receiveBufCount] = ch;
            receiveBufCount = receiveBufCount + 1;
            if (0x1ff < receiveBufCount) {
              gemdos(0x40,fhandleW,0x200,receiveBuf);
              receiveBufCount = 0;
            }
          }
          if (VT100Vars->VT100Mode == NO) {
            if (ch == 0x1b) {
              VT100Vars->escDetected = YES;
            }
            else if (VT100Vars->escDetected == YES) {
              VT52_Esc(ch);
            }
            else {
              device_send_byte(CON,ch);
            }
          }
          else {
            VT100_Parser(ch);
          }
        }
      }
      if ((VT100Vars->statusLineEnabled != NO) && (VT100Vars->timeRedrawCounter == 0)) {
        print_time();
      }
      byteCount = device_has_data(CON);
    } while (byteCount == 0);
    do {
    } while (VT100Vars->scrollMode != SCROLL_MODE_ACTIVE);
    read_keyboard();
    if (false) {
switchD_00fa29ea_caseD_11:
      if (((VT100Vars->device == CON) && (VT100Vars->keyASCII == '#')) && (VT100Vars->englishPound == YES)) {
        VT100Vars->vt100_character_set_g0_selected = NO;
        VT100Vars->vt100_character_set_g1 = VT100_CHARACTER_SET_0_GRAPHICS_AND_LINE;
        VT100Vars->vt100_charater_set_current = VT100_CHARACTER_SET_0_GRAPHICS_AND_LINE;
        LINEA_set_monospace_font();
        print_char_width('}');
        VT100Vars->vt100_character_set_g0_selected = YES;
        VT100Vars->vt100_charater_set_current = VT100Vars->vt100_character_set_g0;
        LINEA_set_monospace_font();
      }
      else {
        device_send_byte(VT100Vars->device,VT100Vars->keyASCII);
      }
    }
    else {
      switch(VT100Vars->keyScancode) {
      case SCANCODE_Q:
        if (VT100Vars->keyASCII == 17) {
          if (VT100Vars->field48_0x67a == NO) {
            VT100Vars->field48_0x67a = YES;
            device_send_byte(VT100Vars->device,VT100Vars->keyASCII);
          }
        }
        else {
          device_send_byte(VT100Vars->device,VT100Vars->keyASCII);
        }
        break;
      default:
        goto switchD_00fa29ea_caseD_11;
      case SCANCODE_R:
        if ((VT100Vars->keyASCII == 0) && (VT100Vars->bufferCaptureFlag != NO)) {
          VT100Vars->receiveActive = VT100Vars->receiveActive ^ 1;
          if (VT100Vars->receiveActive == NO) {
            gemdos(0x40,fhandleW,(int)receiveBufCount,receiveBuf);
            gemdos(0x3e,fhandleW);
            print_string("FILE CLOSED!!\r\n");
          }
          else {
            get_filename();
            fhandleW = gemdos(0x3c,VT100Vars->filename,0);
            receiveBufCount = 0;
            print_string("READY to RECEIVE\r\n");
          }
        }
        else {
          device_send_byte(VT100Vars->device,VT100Vars->keyASCII);
        }
        break;
      case SCANCODE_RETURN:
        if (VT100Vars->keyASCII == '\r') {
          device_send_byte(VT100Vars->device,'\r');
          if (VT100Vars->newlineOn != NO) {
            device_send_byte(VT100Vars->device,'\n');
          }
        }
        else if ((VT100Vars->keyASCII == '\n') && (device_send_byte(VT100Vars->device,'\n'), VT100Vars->newlineOn != NO)) {
          device_send_byte(VT100Vars->device,'\r');
        }
        break;
      case SCANCODE_S:
        if ((VT100Vars->keyASCII == 0) && (VT100Vars->bufferCaptureFlag != NO)) {
          get_filename();
          fhandleR = gemdos(0x3d,VT100Vars->filename,0);
          if (fhandleR < 0x8000) {
            bch = -89;
            print_string("TRANSMITTING...\r\n");
            do {
              byteCount = gemdos(0x3f,fhandleR,0x200,buf);
              for (i = 0; i < (short)byteCount; i = i + 1) {
                if (bch == '\r') {
                  if (buf[i] != '\n') {
                    device_send_byte(VT100Vars->device,buf[i]);
                  }
                }
                else {
                  device_send_byte(VT100Vars->device,buf[i]);
                }
                bch = buf[i];
              }
            } while (0 < (short)byteCount);
            gemdos(0x3e,fhandleR);
            print_string("FILE TRANSFER FINISHED!!\r\n");
          }
          else {
            print_string("FILENAME ERROR!! MAKE SURE FILE EXISTS!\r\n");
          }
        }
        else {
          if (VT100Vars->keyASCII == '\x13') {
            VT100Vars->field48_0x67a = NO;
          }
          device_send_byte(VT100Vars->device,VT100Vars->keyASCII);
        }
        break;
      case SCANCODE_F1:
      case SCANCODE_F2:
      case SCANCODE_F3:
      case SCANCODE_F4:
      case SCANCODE_F5:
      case SCANCODE_F6:
      case SCANCODE_F7:
      case SCANCODE_F8:
      case SCANCODE_F9:
      case SCANCODE_F10:
        VT100_send_str(VT100Vars->fkeyTable + (short)(((char)VT100Vars->keyScancode + -0x3b) * 0x40));
        break;
      case SCANCODE_CLEAR_HOME:
        if (VT100Vars->keyASCII == 0) {
          VT52_send_esc_H_home();
        }
        else {
          VT52_send_esc_E_clear_screen();
        }
        break;
      case SCANCODE_UP:
        device_send_byte(VT100Vars->device,'\x1b');
        if (VT100Vars->VT100Mode != NO) {
          if (VT100Vars->cursorKeyMode == NO) {
            device_send_byte(VT100Vars->device,'[');
          }
          else {
            device_send_byte(VT100Vars->device,'O');
          }
        }
        device_send_byte(VT100Vars->device,'A');
        break;
      case SCANCODE_NUM_MINUS:
        if (VT100Vars->VT52NumericMode == YES) {
          device_send_byte(VT100Vars->device,'-');
        }
        else {
          VT100_send_str("\x1bOm");
        }
        break;
      case SCANCODE_LEFT:
        device_send_byte(VT100Vars->device,'\x1b');
        if (VT100Vars->VT100Mode != NO) {
          if (VT100Vars->cursorKeyMode == NO) {
            device_send_byte(VT100Vars->device,'[');
          }
          else {
            device_send_byte(VT100Vars->device,'O');
          }
        }
        device_send_byte(VT100Vars->device,'D');
        break;
      case SCANCODE_RIGHT:
        device_send_byte(VT100Vars->device,'\x1b');
        if (VT100Vars->VT100Mode != NO) {
          if (VT100Vars->cursorKeyMode == NO) {
            device_send_byte(VT100Vars->device,'[');
          }
          else {
            device_send_byte(VT100Vars->device,'O');
          }
        }
        device_send_byte(VT100Vars->device,'C');
        break;
      case SCANCODE_NUM_PLUS:
        if (VT100Vars->VT52NumericMode == YES) {
          device_send_byte(VT100Vars->device,',');
        }
        else {
          VT100_send_str("\x1bOl");
        }
        break;
      case SCANCODE_DOWN:
        device_send_byte(VT100Vars->device,'\x1b');
        if (VT100Vars->VT100Mode != NO) {
          if (VT100Vars->cursorKeyMode == NO) {
            device_send_byte(VT100Vars->device,'[');
          }
          else {
            device_send_byte(VT100Vars->device,'O');
          }
        }
        device_send_byte(VT100Vars->device,'B');
        break;
      case SCANCODE_INSERT:
        if (VT100Vars->keyASCII == '0') {
          VT100Vars->scrollMode = SCROLL_MODE_STOP;
        }
        else if ((VT100Vars->keyKbshift & 4) == 0) {
          VT100Vars->transmissionActiveFlag = YES;
        }
        else {
          xbios(0x1e,0x10);
          VT100Vars->scrollMode = SCROLL_MODE_STOP_FOR_BREAK;
        }
        break;
      case SCANCODE_SHIFT_F1:
      case SCANCODE_SHIFT_F2:
      case SCANCODE_SHIFT_F3:
      case SCANCODE_SHIFT_F4:
      case SCANCODE_SHIFT_F5:
      case SCANCODE_SHIFT_F6:
      case SCANCODE_SHIFT_F7:
      case SCANCODE_SHIFT_F8:
      case SCANCODE_SHIFT_F9:
      case SCANCODE_SHIFT_F10:
        VT100_send_str(VT100Vars->fkeyTable + (short)(((char)VT100Vars->keyScancode + -0x4a) * 0x40));
        break;
      case SCANCODE_UNDO:
        VT100Vars->quitTerminal = YES;
        break;
      case SCANCODE_HELP:
        device_send_byte(CON,'\x13');
        VT100_save_cursor_and_attr();
        print_string("\x1bf");
        i = 400;
        uVar2 = (undefined2)((uint)VT100Vars->screenMem >> 0x10);
        uVar3 = SUB42(VT100Vars->screenMem,0);
        plVar1 = (long *)xbios(2);
        memmove_up(plVar1,(long *)CONCAT22(uVar2,uVar3),i);
        print_string("\x1be");
        VT100Vars->save_maxLine = VT100Vars->maxLine;
        VT100Vars->maxLine = 0x18;
        LINEA_set_max_cursor_line();
        VT100Vars->printWithEsc = YES;
        if (VT100Vars->wraparoundOn != NO) {
          print_string("\x1bw");
        }
        if (VT100Vars->charAttr_reverse != NO) {
          VT52_send_esc_p_reverse_video();
        }
        setup_mode_a_tabs();
        if (VT100Vars->wraparoundOn != NO) {
          print_string("\x1bv");
        }
        if (VT100Vars->charAttr_reverse != NO) {
          VT52_send_esc_p_reverse_video();
        }
        VT100Vars->printWithEsc = NO;
        VT100Vars->maxLine = VT100Vars->save_maxLine;
        LINEA_set_max_cursor_line();
        print_string("\x1bf");
        if (VT100Vars->statusLineEnabled == NO) {
          byteCount = xbios(4);
          if (byteCount == 2) {
            local_40a = 1;
          }
          else {
            local_40a = 2;
          }
          memmove_up((long *)0x0,(long *)(VT100Vars->screenMem + (short)(VT100Vars->character_cell_height * local_40a) * 1920),VT100Vars->character_cell_height * local_40a);
        }
        i = 400;
        plVar1 = (long *)xbios(2);
        memmove_up((long *)VT100Vars->screenMem,plVar1,i);
        if (VT100Vars->statusLineEnabled != NO) {
          print_online_status();
          print_time();
        }
        print_string("\x1be");
        VT100_restore_cursor_and_attr();
        if (VT100Vars->resetEmulator != NO) {
          load_settings();
        }
        device_send_byte(CON,'\x11');
        break;
      case SCANCODE_NUM_BRACKET_OPEN:
      case SCANCODE_NUM_BRACKET_CLOSE:
      case SCANCODE_NUM_DIV:
      case SCANCODE_NUM_MUL:
        VT100_send_str("\x1bO");
        device_send_byte(VT100Vars->device,VT100Vars->keyScancode + ~SCANCODE_E);
        break;
      case SCANCODE_NUM_7:
      case SCANCODE_NUM_8:
      case SCANCODE_NUM_9:
        if (VT100Vars->VT52NumericMode == YES) {
          device_send_byte(VT100Vars->device,VT100Vars->keyScancode + ~SCANCODE_V);
        }
        else {
          VT100_send_str("\x1bO");
          device_send_byte(VT100Vars->device,VT100Vars->keyScancode + SCANCODE_Q);
        }
        break;
      case SCANCODE_NUM_4:
      case SCANCODE_NUM_5:
      case SCANCODE_NUM_6:
        if (VT100Vars->VT52NumericMode == YES) {
          device_send_byte(VT100Vars->device,VT100Vars->keyScancode + ~SCANCODE_SLASH);
        }
        else {
          VT100_send_str("\x1bO");
          device_send_byte(VT100Vars->device,VT100Vars->keyScancode + SCANCODE_9);
        }
        break;
      case SCANCODE_NUM_1:
      case SCANCODE_NUM_2:
      case SCANCODE_NUM_3:
        if (VT100Vars->VT52NumericMode == YES) {
          device_send_byte(VT100Vars->device,VT100Vars->keyScancode + ~SCANCODE_F1);
        }
        else {
          VT100_send_str("\x1bO");
          device_send_byte(VT100Vars->device,VT100Vars->keyScancode + SCANCODE_3);
        }
        break;
      case SCANCODE_NUM_0:
        if (VT100Vars->VT52NumericMode == YES) {
          device_send_byte(VT100Vars->device,'0');
        }
        else {
          VT100_send_str("\x1bOp");
        }
        break;
      case SCANCODE_NUM_DOT:
        if (VT100Vars->VT52NumericMode == YES) {
          device_send_byte(VT100Vars->device,'.');
        }
        else {
          VT100_send_str("\x1bOn");
        }
        break;
      case SCANCODE_NUM_ENTER:
        if (VT100Vars->VT52NumericMode == YES) {
          if (VT100Vars->keyASCII == '\r') {
            device_send_byte(VT100Vars->device,'\r');
            if (VT100Vars->newlineOn != NO) {
              device_send_byte(VT100Vars->device,'\n');
            }
          }
          else if ((VT100Vars->keyASCII == '\n') && (device_send_byte(VT100Vars->device,'\n'), VT100Vars->newlineOn != NO)) {
            device_send_byte(VT100Vars->device,'\r');
          }
        }
        else {
          VT100_send_str("\x1bOM");
        }
        if (VT100Vars->keyASCII == '\n') {
          VT100Vars->lineAtATimePrinting = VT100Vars->lineAtATimePrinting ^ 1;
        }
      }
    }
    if (VT100Vars->quitTerminal != NO) {
      return;
    }
  } while( true );
}



void VT52_Esc(char ch)

{
  if (ch == '<') {
    VT100Vars->VT100Mode = YES;
  }
  else {
    device_send_byte(AUX,'\x1b');
    if (ch == 'Z') {
      device_send_byte(AUX,'/');
    }
    device_send_byte(AUX,ch);
  }
  VT100Vars->escDetected = NO;
  return;
}



void VT100_Programmable_LEDs(short led)

{
  short i;
  
  switch(led) {
  case 0:
    for (i = 0; i < 4; i = i + 1) {
      VT100Vars->l1_l2_l3_l4[i] = NO;
    }
    break;
  case 1:
  case 2:
  case 3:
  case 4:
    VT100Vars->l1_l2_l3_l4[led + -1] = YES;
  }
  if (VT100Vars->statusLineEnabled != NO) {
    print_online_status();
  }
  return;
}



void VT100_Erase_J(short mode)

{
  int16_t maxline;
  
  if (mode == 0) {
    maxline = VT100Vars->maxLine;
    VT100Vars->maxLine = 24;
    LINEA_set_max_cursor_line();
    print_string("\x1bJ");
    VT100Vars->maxLine = maxline;
    LINEA_set_max_cursor_line();
  }
  else if (mode == 1) {
    print_string("\x1bd");
  }
  else if (mode == 2) {
    LINEA_get_cursor_position();
    maxline = VT100Vars->maxLine;
    VT100Vars->maxLine = 24;
    LINEA_set_max_cursor_line();
    VT52_send_esc_E_clear_screen();
    VT100Vars->maxLine = maxline;
    LINEA_set_max_cursor_line();
    v_curaddress(VT100Vars->vdi_vhandle,VT100Vars->cursorLine,VT100Vars->cursorColumn);
    VT100Vars->vt100_font = VT100_FONT_SINGLE_WIDTH_SINGLE_HEIGHT;
    LINEA_set_monospace_font();
  }
  return;
}



void VT100_Erase_K(short mode)

{
  if (mode != 0) {
    if (mode == 1) {
      print_string("\x1bo");
      return;
    }
    if (mode != 2) {
      return;
    }
    device_send_byte(CON,'\r');
  }
  VT52_send_esc_K_erase_to_end_of_line();
  return;
}



void VT100_Character_Attributes(short mode)

{
  if (true) {
    switch(mode) {
    case 0:
      VT100Vars->charAttr_bold = NO;
      VT100Vars->charAttr_underscore = NO;
      VT100Vars->charAttr_blink = NO;
      VT100Vars->charAttr_reverse = NO;
      VT52_send_esc_p_reverse_video();
      break;
    case 1:
      VT100Vars->charAttr_bold = YES;
      break;
    case 4:
      VT100Vars->charAttr_underscore = YES;
      break;
    case 5:
      VT100Vars->charAttr_blink = YES;
      break;
    case 7:
      VT100Vars->charAttr_reverse = YES;
      VT52_send_esc_p_reverse_video();
    }
  }
  return;
}



void VT100_Reports(short report)

{
  VT100_send_str("\x1b[");
  if (report == 5) {
    VT100_send_str("0n");
  }
  else if (report == 6) {
    LINEA_get_cursor_position();
    device_send_byte(VT100Vars->device,(char)VT100Vars->cursorLine);
    device_send_byte(VT100Vars->device,';');
    device_send_byte(VT100Vars->device,(char)VT100Vars->cursorColumn);
    device_send_byte(VT100Vars->device,'R');
  }
  return;
}



void VT100_SetModes(short mode)

{
  void *saveSSP;
  byte bVar1;
  
  if (true) {
    switch(mode) {
    case 1:
      VT100Vars->cursorKeyMode = YES;
      break;
    case 4:
      VT100Vars->smoothScrolling = YES;
      break;
    case 5:
      VT100Vars->lightBackground = YES;
      xbios(7,0,0x777);
      xbios(7,3,0);
      xbios(7,0xf,0);
      break;
    case 6:
      VT100Vars->originMode = YES;
      break;
    case 7:
      print_string("\x1bv");
      VT100Vars->wraparoundOn = YES;
      break;
    case 8:
      saveSSP = gemdos(0x20,(void *)0x0);
      bVar1 = read_byte(&conterm);
      write_byte(&conterm,bVar1 | CONTERM_KEY_REPEAT);
      gemdos(0x20,saveSSP);
      VT100Vars->autorepeat = YES;
      break;
    case 0x14:
      VT100Vars->newlineOn = YES;
    }
  }
  return;
}



void VT100_ResetModes(short mode)

{
  void *saveSSP;
  byte bVar1;
  
  if (true) {
    switch(mode) {
    case 1:
      VT100Vars->cursorKeyMode = NO;
      break;
    case 2:
      VT100Vars->VT100Mode = NO;
      break;
    case 3:
      VT52_send_esc_E_clear_screen();
      break;
    case 4:
      VT100Vars->smoothScrolling = NO;
      break;
    case 5:
      VT100Vars->lightBackground = NO;
      xbios(7,0,0);
      xbios(7,3,0x777);
      xbios(7,0xf,0x777);
      break;
    case 6:
      VT100Vars->originMode = NO;
      break;
    case 7:
      print_string("\x1bw");
      VT100Vars->wraparoundOn = NO;
      break;
    case 8:
      saveSSP = gemdos(0x20,(void *)0x0);
      bVar1 = read_byte(&conterm);
      write_byte(&conterm,bVar1 & 5);
      gemdos(0x20,saveSSP);
      VT100Vars->autorepeat = NO;
      break;
    case 0x14:
      VT100Vars->newlineOn = NO;
    }
  }
  return;
}



void VT100_save_cursor_and_attr(void)

{
  VT100Vars->state_saved_flag = YES;
  VT100Vars->saved_font = VT100Vars->vt100_font;
  VT100Vars->saved_vt100_character_set_g0_selected = VT100Vars->vt100_character_set_g0_selected;
  VT100Vars->saved_vt100_charater_set_current = VT100Vars->vt100_charater_set_current;
  VT100Vars->saved_unused_0x838 = VT100Vars->unused_0x838;
  LINEA_get_cursor_position();
  VT100Vars->saved_cursorLine2 = VT100Vars->cursorLine;
  VT100Vars->saved_cursorColumn = VT100Vars->cursorColumn;
  return;
}



void VT100_restore_cursor_and_attr(void)

{
  if (VT100Vars->state_saved_flag != NO) {
    VT100Vars->state_saved_flag = NO;
    VT100Vars->vt100_font = VT100Vars->saved_font;
    VT100Vars->vt100_character_set_g0_selected = VT100Vars->saved_vt100_character_set_g0_selected;
    VT100Vars->vt100_charater_set_current = VT100Vars->saved_vt100_charater_set_current;
    VT100Vars->unused_0x838 = VT100Vars->saved_unused_0x838;
    LINEA_set_monospace_font();
    v_curaddress(VT100Vars->vdi_vhandle,VT100Vars->saved_cursorLine2,VT100Vars->saved_cursorColumn);
    VT100_check_line_clipping();
  }
  return;
}



short VT100_parse_number(void)

{
  short j;
  short i;
  
  for (i = 0; i < 0x80; i = i + 1) {
    VT100Vars->numberBuf[i] = 0;
  }
  j = 0;
  for (i = 0; i < VT100Vars->inputLen; i = i + 1) {
    if ((VT100Vars->esc_sqbr_buf[i] < '0') || ('9' < VT100Vars->esc_sqbr_buf[i])) {
      j = j + 1;
    }
    else {
      VT100Vars->numberBuf[j] = VT100Vars->numberBuf[j] * 10 + (short)VT100Vars->esc_sqbr_buf[i] + -0x30;
      if ((short)(i + 1) == (short)VT100Vars->inputLen) {
        j = j + 1;
      }
    }
  }
  return j;
}



void VT100_process_callback(void)

{
  short clount;
  short j;
  short i;
  
  if (VT100Vars->inputLen == 0) {
    (*(code *)VT100Vars->vt100_callback_ptr)(VT100Vars->vdi_vhandle);
  }
  else {
    clount = VT100_parse_number();
    for (i = 0; i < clount; i = i + 1) {
      for (j = 0; j < VT100Vars->numberBuf[i]; j = j + 1) {
        (*(code *)VT100Vars->vt100_callback_ptr)(VT100Vars->vdi_vhandle);
      }
    }
  }
  VT100Vars->escDetected = NO;
  return;
}



void VT100_cmd_with_mode(void)

{
  short count;
  short i;
  
  if (VT100Vars->inputLen == 0) {
    (*(code *)VT100Vars->vt100_callback_ptr)(0);
  }
  else {
    count = VT100_parse_number();
    for (i = 0; i < count; i = i + 1) {
      (*(code *)VT100Vars->vt100_callback_ptr)(VT100Vars->numberBuf[i]);
    }
  }
  VT100Vars->escDetected = NO;
  return;
}



void VT100_print_controlCharacter(char ch)

{
  if (VT100Vars->controlCharactersVisible != NO) {
    if (VT100Vars->charAttr_reverse == NO) {
      VT52_send_esc_p_reverse_video();
      device_send_byte(CON,ch + '@');
      VT52_send_esc_p_reverse_video();
    }
    else {
      VT52_send_esc_p_reverse_video();
      device_send_byte(CON,ch + '@');
      VT52_send_esc_p_reverse_video();
    }
  }
  return;
}



void VT100_Parser(char ch)

{
  long *plVar1;
  long *src;
  long rez;
  short sVar2;
  short sVar3;
  short i;
  int *piVar4;
  short scrollOffset;
  short lineHeight;
  short panes;
  short lineCount;
  int line;
  
  if ((ch == '\x18') || (ch == '\x1a')) {
    VT100_print_controlCharacter(ch);
    device_send_byte(CON,'\x18');
    VT100Vars->escDetected = NO;
    return;
  }
  if (ch == '\x1b') {
    VT100_print_controlCharacter('\x1b');
    VT100Vars->escDetected = YES;
    VT100Vars->vt100_state = VT100_STATE_ESC;
    return;
  }
  if (VT100Vars->escDetected == NO) {
    sVar2 = 0xb;
    plVar1 = LONG_ARRAY_00fa7462;
    do {
      piVar4 = plVar1;
      if ((int)(short)ch == *piVar4) break;
      sVar2 = sVar2 + -1;
      plVar1 = piVar4 + 1;
    } while (sVar2 != -1);
                    // WARNING: Switch is manually overridden
    switch(piVar4[0xc]) {
    case 0xfa331a:
      VT100_print_controlCharacter(ch);
      device_send_byte(CON,'\r');
      if (VT100Vars->lineAtATimePrinting != NO) {
        device_send_byte(PRINTER,ch);
      }
      break;
    case 0xfa3354:
      VT100_print_controlCharacter(ch);
      VT100_cursor_down_scroll();
      if (VT100Vars->lineAtATimePrinting != NO) {
        device_send_byte(PRINTER,ch);
      }
      break;
    case 0xfa3384:
      VT100_print_controlCharacter(ch);
      VT100_next_tab();
      if (VT100Vars->lineAtATimePrinting != NO) {
        device_send_byte(PRINTER,ch);
      }
      break;
    case 0xfa33b4:
      VT100_print_controlCharacter(ch);
      VT100_send_str(VT100Vars->answerBackMessage);
      break;
    case 0xfa33d4:
      VT100_print_controlCharacter(ch);
      VT100Vars->vt100_character_set_g0_selected = NO;
      VT100Vars->vt100_charater_set_current = VT100Vars->vt100_character_set_g1;
      LINEA_set_monospace_font();
      break;
    case 0xfa3404:
      VT100Vars->vt100_character_set_g0_selected = YES;
      VT100Vars->vt100_charater_set_current = VT100Vars->vt100_character_set_g0;
      LINEA_set_monospace_font();
    case 0xfa3426:
      VT100_print_controlCharacter(ch);
      break;
    case 0xfa3436:
      VT100_print_controlCharacter(ch);
      if ((VT100Vars->marginBellTriggered == NO) && (VT100Vars->cursorColumn < 73)) {
        device_send_byte(CON,'\a');
      }
    case 0xfa346a:
      if ((ch == '#') && (VT100Vars->englishPound != NO)) {
        VT100Vars->vt100_character_set_g0_selected = NO;
        VT100Vars->vt100_character_set_g1 = VT100_CHARACTER_SET_0_GRAPHICS_AND_LINE;
        VT100Vars->vt100_charater_set_current = VT100_CHARACTER_SET_0_GRAPHICS_AND_LINE;
        LINEA_set_monospace_font();
        print_char_width('}');
        VT100Vars->vt100_character_set_g0_selected = YES;
        VT100Vars->vt100_charater_set_current = VT100Vars->vt100_character_set_g0;
        LINEA_set_monospace_font();
      }
      else {
        print_char_width(ch);
      }
      if (VT100Vars->lineAtATimePrinting != NO) {
        device_send_byte(PRINTER,ch);
      }
    }
    if (VT100Vars->marginBellOn == NO) {
      return;
    }
    LINEA_get_cursor_position();
    if ((VT100Vars->marginBellTriggered != NO) && (0x48 < VT100Vars->cursorColumn)) {
      device_send_byte(CON,'\a');
    }
    if (72 < VT100Vars->cursorColumn) {
      VT100Vars->marginBellTriggered = NO;
      return;
    }
    VT100Vars->marginBellTriggered = YES;
    return;
  }
  if (VT100Vars->escDetected != YES) {
    return;
  }
  if (false) {
    return;
  }
  switch(VT100Vars->vt100_state) {
  case VT100_STATE_ESC:
    sVar2 = 0xf;
    plVar1 = s__00fa74c2;
    do {
      piVar4 = plVar1;
      if ((int)(short)ch == *piVar4) break;
      sVar2 = sVar2 + -1;
      plVar1 = piVar4 + 1;
    } while (sVar2 != -1);
                    // WARNING: Switch is manually overridden
    switch(piVar4[0x10]) {
    case 0xfa358a:
      break;
    case 0xfa358e:
      VT100Vars->vt100_state = VT100_STATE_ESC_OPEN_SQBRACKET;
      VT100Vars->inputLen = 0;
      break;
    case 0xfa35a8:
      VT100Vars->vt100_state = VT100_STATE_ESC_HASH;
      break;
    case 0xfa35b8:
      VT100Vars->vt100_state = VT100_STATE_ESC_OPEN_BRACKET;
      break;
    case 0xfa35c8:
      VT100Vars->vt100_state = VT100_STATE_ESC_CLOSE_BRACKET;
      break;
    case 0xfa35d8:
      VT100Vars->VT52NumericMode = NO;
      VT100Vars->escDetected = NO;
      break;
    case 0xfa35f0:
      VT100Vars->VT52NumericMode = YES;
      VT100Vars->escDetected = NO;
      break;
    case 0xfa360a:
      VT100_save_cursor_and_attr();
      VT100Vars->escDetected = NO;
      break;
    case 0xfa361c:
      VT100_restore_cursor_and_attr();
      VT100Vars->escDetected = NO;
      break;
    case 0xfa362e:
      device_send_byte(CON,'\r');
    case 0xfa363c:
      VT100_cursor_down_scroll();
      VT100Vars->escDetected = NO;
      break;
    case 0xfa364e:
      LINEA_get_cursor_position();
      VT100Vars->tabs[VT100Vars->cursorColumn] = 1;
      VT100Vars->escDetected = NO;
      break;
    case 0xfa3676:
      print_string("\x1bf");
      VT100_check_line_clipping();
      if (VT100Vars->cursorLine == VT100Vars->topLine) {
        VT52_send_esc_j_save_cursor_position();
        if (VT100Vars->smoothScrolling == NO) {
          print_string("\x1bL");
        }
        else {
          if (VT100Vars->internalFastScrollingFlag == YES) {
            scrollOffset = 2;
          }
          else {
            scrollOffset = 1;
          }
          lineCount = ((VT100Vars->maxLine - VT100Vars->topLine) + 1) * 16 + scrollOffset * -2;
          panes = 2;
          lineHeight = 8;
          rez = xbios(4);
          if (rez == 2) {
            panes = 1;
            lineHeight = 16;
            lineCount = scrollOffset + lineCount;
          }
          rez = xbios(2);
          plVar1 = (long *)((short)((VT100Vars->topLine + -1) * lineHeight * panes) * 80 + rez);
          src = plVar1 + lineCount * 0x14;
          for (line = 0; line < lineHeight; line = scrollOffset + line) {
            memmove_down(src,src + (short)(scrollOffset * panes) * 0x14,lineCount);
            if (line == 0) {
              memmove_down((long *)0x0,plVar1,panes * scrollOffset);
            }
          }
        }
        VT52_send_esc_Y_direct_cursor_address(VT100Vars->topLine,VT100Vars->cursorColumn);
        VT52_send_esc_k_restore_cursor_position();
      }
      else if (1 < VT100Vars->cursorLine) {
        print_string("\x1bI");
      }
      print_string("\x1be");
      VT100_check_line_clipping();
      VT100Vars->escDetected = NO;
      break;
    case 0xfa3822:
      rs232_send_str("\x1b[?1;0c");
      VT100Vars->escDetected = NO;
      break;
    case 0xfa3838:
      load_settings();
    case 0xfa383c:
      VT100Vars->escDetected = NO;
    }
    break;
  case VT100_STATE_ESC_HASH:
    if (false) goto switchD_00fa39aa_caseD_37;
    switch(ch) {
    case '3':
      VT100Vars->vt100_font = VT100_FONT_DOUBLE_HEIGHT_TOP_HALF;
      LINEA_set_monospace_font();
      VT100Vars->escDetected = NO;
      break;
    case '4':
      VT100Vars->vt100_font = VT100_FONT_DOUBLE_HEIGHT_BOTTOM_HALF;
      LINEA_set_monospace_font();
      VT100Vars->escDetected = NO;
      break;
    case '5':
      VT100Vars->vt100_font = VT100_FONT_SINGLE_WIDTH_SINGLE_HEIGHT;
      LINEA_set_monospace_font();
      VT100Vars->escDetected = NO;
      break;
    case '6':
      VT100Vars->vt100_font = VT100_FONT_DOUBLE_WIDTH_SINGLE_HEIGHT;
      LINEA_set_monospace_font();
      VT100Vars->escDetected = NO;
      break;
    case '8':
      load_settings();
      VT52_send_esc_E_clear_screen();
      VT100Vars->cursorLine = 1;
      while (VT100Vars->cursorLine < 25) {
        VT100Vars->cursorColumn = 1;
        while (VT100Vars->cursorColumn < 81) {
          v_curaddress(VT100Vars->vdi_vhandle,VT100Vars->cursorLine,VT100Vars->cursorColumn);
          device_send_byte(CON,'E');
          VT100Vars->cursorColumn = VT100Vars->cursorColumn + 1;
        }
        VT100Vars->cursorLine = VT100Vars->cursorLine + 1;
      }
      VT52_send_esc_H_home();
    default:
switchD_00fa39aa_caseD_37:
      VT100Vars->escDetected = NO;
    }
    break;
  case VT100_STATE_ESC_OPEN_BRACKET:
    sVar2 = 5;
    plVar1 = s__00fa758a;
    do {
      piVar4 = plVar1;
      if ((int)(short)ch == *piVar4) break;
      sVar2 = sVar2 + -1;
      plVar1 = piVar4 + 1;
    } while (sVar2 != -1);
                    // WARNING: Switch is manually overridden
    switch(piVar4[6]) {
    case 0xfa3a6c:
      VT100Vars->vt100_character_set_g0 = VT100_CHARACTER_SET_A_UK;
      LINEA_set_monospace_font();
      VT100Vars->escDetected = NO;
      break;
    case 0xfa3a88:
      VT100Vars->vt100_character_set_g0 = VT100_CHARACTER_SET_B_USASCII;
      LINEA_set_monospace_font();
      VT100Vars->escDetected = NO;
      break;
    case 0xfa3aa4:
      VT100Vars->vt100_character_set_g0 = VT100_CHARACTER_SET_0_GRAPHICS_AND_LINE;
      LINEA_set_monospace_font();
      VT100Vars->escDetected = NO;
      break;
    case 0xfa3ac0:
      VT100Vars->vt100_character_set_g0 = VT100_CHARACTER_SET_1;
      LINEA_set_monospace_font();
      VT100Vars->escDetected = NO;
      break;
    case 0xfa3adc:
      VT100Vars->vt100_character_set_g0 = VT100_CHARACTER_SET_2;
      LINEA_set_monospace_font();
    case 0xfa3aec:
      VT100Vars->escDetected = NO;
    }
    break;
  case VT100_STATE_ESC_CLOSE_BRACKET:
    sVar2 = 5;
    plVar1 = s__00fa755a;
    do {
      piVar4 = plVar1;
      if ((int)(short)ch == *piVar4) break;
      sVar2 = sVar2 + -1;
      plVar1 = piVar4 + 1;
    } while (sVar2 != -1);
                    // WARNING: Switch is manually overridden
    switch(piVar4[6]) {
    case 0xfa39ba:
      VT100Vars->vt100_character_set_g1 = VT100_CHARACTER_SET_A_UK;
      LINEA_set_monospace_font();
      VT100Vars->escDetected = NO;
      break;
    case 0xfa39d6:
      VT100Vars->vt100_character_set_g1 = VT100_CHARACTER_SET_B_USASCII;
      LINEA_set_monospace_font();
      VT100Vars->escDetected = NO;
      break;
    case 0xfa39f2:
      VT100Vars->vt100_character_set_g1 = VT100_CHARACTER_SET_0_GRAPHICS_AND_LINE;
      LINEA_set_monospace_font();
      VT100Vars->escDetected = NO;
      break;
    case 0xfa3a0e:
      VT100Vars->vt100_character_set_g1 = VT100_CHARACTER_SET_1;
      LINEA_set_monospace_font();
      VT100Vars->escDetected = NO;
      break;
    case 0xfa3a2a:
      VT100Vars->vt100_character_set_g1 = VT100_CHARACTER_SET_2;
      LINEA_set_monospace_font();
    case 0xfa3a3a:
      VT100Vars->escDetected = NO;
    }
    break;
  case VT100_STATE_ESC_OPEN_SQBRACKET:
    sVar2 = 0x12;
    plVar1 = s__00fa75ba;
    do {
      piVar4 = plVar1;
      if ((int)(short)ch == *piVar4) break;
      sVar2 = sVar2 + -1;
      plVar1 = piVar4 + 1;
    } while (sVar2 != -1);
                    // WARNING: Switch is manually overridden
    switch(piVar4[0x13]) {
    case 0xfa3b1e:
      LINEA_get_cursor_position();
      if (VT100Vars->cursorLine != VT100Vars->topLine) {
        VT100Vars->vt100_callback_ptr = VT52_send_esc_A_cursor_up;
        VT100_process_callback();
        VT100_check_line_clipping();
      }
      break;
    case 0xfa3b54:
      LINEA_get_cursor_position();
      if (VT100Vars->cursorLine != VT100Vars->maxLine) {
        VT100Vars->vt100_callback_ptr = VT52_send_esc_B_cursor_down;
        VT100_process_callback();
        VT100_check_line_clipping();
      }
      break;
    case 0xfa3b8a:
      VT100Vars->vt100_callback_ptr = VT52_send_esc_C_cursor_right;
      VT100_process_callback();
      break;
    case 0xfa3ba0:
      VT100Vars->vt100_callback_ptr = VT52_send_esc_D_cursor_left;
      VT100_process_callback();
      break;
    case 0xfa3bb6:
      LINEA_get_cursor_position();
      VT100Vars->saved_cursorLine = VT100Vars->cursorLine;
      if (VT100Vars->inputLen == 0) {
        VT100Vars->cursorLine = 1;
        VT100Vars->cursorColumn = 1;
      }
      else {
        VT100_parse_number();
        VT100Vars->cursorLine = VT100Vars->numberBuf[0];
        VT100Vars->cursorColumn = VT100Vars->numberBuf[1];
      }
      if (VT100Vars->cursorLine < 1) {
        VT100Vars->cursorLine = 1;
      }
      if (VT100Vars->cursorColumn < 1) {
        VT100Vars->cursorColumn = 1;
      }
      if (VT100Vars->saved_cursorLine != VT100Vars->cursorLine) {
        VT100Vars->vt100_font = VT100_FONT_SINGLE_WIDTH_SINGLE_HEIGHT;
        LINEA_set_monospace_font();
      }
      if (VT100Vars->maxLine < VT100Vars->cursorLine) {
        if (VT100Vars->originMode == NO) {
          VT100Vars->bottonLine = VT100Vars->maxLine;
          VT100Vars->maxLine = 24;
          LINEA_set_max_cursor_line();
          v_curaddress(VT100Vars->vdi_vhandle,VT100Vars->cursorLine,VT100Vars->cursorColumn);
        }
        else {
          v_curaddress(VT100Vars->vdi_vhandle,VT100Vars->maxLine,VT100Vars->cursorColumn);
        }
      }
      else if ((VT100Vars->originMode == NO) || (VT100Vars->topLine <= VT100Vars->cursorLine)) {
        v_curaddress(VT100Vars->vdi_vhandle,VT100Vars->cursorLine,VT100Vars->cursorColumn);
      }
      else {
        v_curaddress(VT100Vars->vdi_vhandle,VT100Vars->topLine,VT100Vars->cursorColumn);
      }
      VT100_check_line_clipping();
      VT100Vars->escDetected = NO;
      break;
    case 0xfa3d92:
      VT100Vars->vt100_callback_ptr = VT100_Erase_J;
      VT100_cmd_with_mode();
      break;
    case 0xfa3da8:
      VT100Vars->vt100_callback_ptr = VT100_Erase_K;
      VT100_cmd_with_mode();
      break;
    case 0xfa3dbe:
      VT100_parse_number();
      if (VT100Vars->numberBuf[0] == 0) {
        rs232_send_str("\x1b[?1;0c");
      }
      VT100Vars->escDetected = NO;
      break;
    case 0xfa3de8:
      sVar2 = VT100_parse_number();
      for (i = 0; i < sVar2; i = i + 1) {
        if (VT100Vars->numberBuf[i] == 0) {
          LINEA_get_cursor_position();
          VT100Vars->tabs[VT100Vars->cursorColumn] = 0;
        }
        else if (VT100Vars->numberBuf[i] == 3) {
          for (sVar3 = 0; sVar3 < 81; sVar3 = sVar3 + 1) {
            VT100Vars->tabs[sVar3] = 0;
          }
        }
      }
      VT100Vars->escDetected = NO;
      break;
    case 0xfa3e56:
      VT100Vars->vt100_callback_ptr = VT100_SetModes;
      VT100_cmd_with_mode();
      break;
    case 0xfa3e6c:
      VT100Vars->vt100_callback_ptr = VT100_ResetModes;
      VT100_cmd_with_mode();
      break;
    case 0xfa3e82:
      VT100Vars->vt100_callback_ptr = VT100_Character_Attributes;
      VT100_cmd_with_mode();
      break;
    case 0xfa3e98:
      VT100Vars->vt100_callback_ptr = VT100_Reports;
      VT100_cmd_with_mode();
      break;
    case 0xfa3eae:
      VT100Vars->vt100_callback_ptr = VT100_Programmable_LEDs;
      VT100_cmd_with_mode();
      break;
    case 0xfa3ec4:
      if (VT100Vars->inputLen == 0) {
        VT100Vars->topLine = 1;
        VT100Vars->maxLine = 24;
      }
      else {
        VT100_parse_number();
        VT100Vars->topLine = VT100Vars->numberBuf[0];
        VT100Vars->maxLine = VT100Vars->numberBuf[1];
      }
      if (VT100Vars->topLine < 1) {
        VT100Vars->topLine = 1;
      }
      if (VT100Vars->maxLine < 1) {
        VT100Vars->maxLine = 24;
      }
      if ((short)(VT100Vars->maxLine - VT100Vars->topLine) < 2) {
        VT100Vars->maxLine = VT100Vars->topLine + 2;
      }
      VT100Vars->bottonLine = VT100Vars->maxLine;
      LINEA_set_max_cursor_line();
      VT52_send_esc_H_home();
      LINEA_get_cursor_position();
      VT100_check_line_clipping();
      VT100Vars->escDetected = NO;
      break;
    case 0xfa3faa:
      VT100_parse_number();
      if ((VT100Vars->numberBuf[0] == 0) || (VT100Vars->numberBuf[0] == 1)) {
        if (VT100Vars->numberBuf[0] == 0) {
          VT100Vars->unused_0x6ac = YES;
        }
        else {
          VT100Vars->unused_0x6ac = NO;
        }
        VT100_send_str("\x1b[");
        device_send_byte(VT100Vars->device,(char)VT100Vars->numberBuf[0] + '2');
        device_send_byte(VT100Vars->device,';');
        if (VT100Vars->parityEnabled == YES) {
          device_send_byte(VT100Vars->device,VT100Vars->evenParity + '4');
        }
        else {
          device_send_byte(VT100Vars->device,'1');
        }
        device_send_byte(VT100Vars->device,';');
        if (VT100Vars->eightBits == NO) {
          device_send_byte(VT100Vars->device,'2');
        }
        else {
          device_send_byte(VT100Vars->device,'1');
        }
        device_send_byte(VT100Vars->device,';');
        device_send_byte(VT100Vars->device,VT100Vars->baudRate * -8 + 'x');
        device_send_byte(VT100Vars->device,';');
        device_send_byte(VT100Vars->device,VT100Vars->baudRate * -8 + 'x');
        VT100_send_str(";1;0x");
      }
    case 0xfa4136:
      VT100Vars->escDetected = NO;
      break;
    case 0xfa4142:
      VT100Vars->esc_sqbr_buf[(short)VT100Vars->inputLen] = ch;
      VT100Vars->inputLen = VT100Vars->inputLen + 1;
    }
  }
  return;
}



void VT100_next_tab(void)

{
  short column;
  
  LINEA_get_cursor_position();
  column = VT100Vars->cursorColumn;
  do {
    column = column + 1;
    if (80 < column) break;
  } while (VT100Vars->tabs[column] == 0);
  VT100Vars->cursorColumn = column;
  v_curaddress(VT100Vars->vdi_vhandle,VT100Vars->cursorLine,VT100Vars->cursorColumn);
  return;
}



void VT100_cursor_down_scroll(void)

{
  long *dst;
  short sVar1;
  short sVar2;
  long rez;
  short local_1c;
  short fontHeight;
  short planes;
  short local_16;
  int local_14;
  
  VT100Vars->vt100_font = VT100_FONT_SINGLE_WIDTH_SINGLE_HEIGHT;
  LINEA_set_monospace_font();
  VT100_check_line_clipping();
  if ((VT100Vars->lineClipping == VT100_LINE_CLIPPING_BOTTOM) || (VT100Vars->lineClipping == VT100_LINE_CLIPPING_TOP)) {
    VT52_send_esc_B_cursor_down();
  }
  else if (VT100Vars->cursorLine == VT100Vars->maxLine) {
    VT52_send_esc_f_cursor_off();
    if (VT100Vars->smoothScrolling == NO) {
      v_curaddress(VT100Vars->vdi_vhandle,VT100Vars->topLine,1);
      print_string("\x1bM");
    }
    else {
      if (VT100Vars->internalFastScrollingFlag == YES) {
        local_1c = 2;
      }
      else {
        local_1c = 1;
      }
      local_16 = ((VT100Vars->maxLine - VT100Vars->topLine) + 1) * 0x10 + local_1c * -2;
      planes = 2;
      fontHeight = 8;
      rez = xbios(4);
      if (rez == 2) {
        planes = 1;
        fontHeight = 16;
        local_16 = local_1c + local_16;
      }
      rez = xbios(2);
      dst = (long *)((short)((VT100Vars->topLine + -1) * fontHeight * planes) * 80 + rez);
      sVar1 = VT100Vars->maxLine;
      sVar2 = VT100Vars->topLine;
      for (local_14 = 0; local_14 < fontHeight; local_14 = local_1c + local_14) {
        memmove_up(dst + (short)(local_1c * planes) * 0x14,dst,local_16);
        if (local_14 == 0) {
          memmove_up((long *)0x0,dst + (short)(((sVar1 - sVar2) + 1) * fontHeight * planes) * 0x14 + (short)(local_1c * planes) * -0x14,planes * local_1c);
        }
      }
    }
    VT52_send_esc_e_cursor_on();
  }
  else {
    device_send_byte(CON,'\n');
  }
  VT100_check_line_clipping();
  return;
}



void VT100_check_line_clipping(void)

{
  LINEA_get_cursor_position();
  if (VT100Vars->cursorLine < VT100Vars->topLine) {
    VT100Vars->lineClipping = VT100_LINE_CLIPPING_TOP;
  }
  else if (VT100Vars->bottonLine < VT100Vars->cursorLine) {
    VT100Vars->lineClipping = VT100_LINE_CLIPPING_BOTTOM;
  }
  else {
    VT100Vars->lineClipping = VT100_LINE_CLIPPING_NO;
    VT100Vars->maxLine = VT100Vars->bottonLine;
    LINEA_set_max_cursor_line();
  }
  return;
}



void setup_mode_a_tabs(void)

{
  long *plVar1;
  short i;
  int *piVar2;
  BOOLs eraseLineFlag;
  
  setup_mode_draw_tabs();
  eraseLineFlag = NO;
  VT100Vars->exitSetupMode_A = NO;
  do {
    read_keyboard();
    if (eraseLineFlag != NO) {
      erase_line();
      eraseLineFlag = NO;
    }
    i = 0x12;
    plVar1 = LONG_ARRAY_00fa766a;
    do {
      piVar2 = plVar1;
      if ((int)(short)(char)VT100Vars->keyScancode == *piVar2) break;
      i = i + -1;
      plVar1 = piVar2 + 1;
    } while (i != -1);
                    // WARNING: Switch is manually overridden
    switch(piVar2[0x13]) {
    case 0xfa44c6:
      VT100Vars->quitTerminal = YES;
    case 0xfa44d2:
      VT100Vars->exitSetupMode_A = YES;
      break;
    case 0xfa44e2:
      VT52_send_esc_j_save_cursor_position();
      v_curaddress(VT100Vars->vdi_vhandle,22,1);
      print_string("USE THE MONITOR CONTROLS                  ");
      eraseLineFlag = YES;
      VT52_send_esc_k_restore_cursor_position();
      break;
    case 0xfa4518:
      VT52_send_esc_D_cursor_left();
      break;
    case 0xfa4520:
      VT52_send_esc_C_cursor_right();
      break;
    case 0xfa4528:
      device_send_byte(CON,'\r');
      break;
    case 0xfa453a:
      VT100_next_tab();
      break;
    case 0xfa4542:
      LINEA_get_cursor_position();
      VT100Vars->tabs[VT100Vars->cursorColumn] = VT100Vars->tabs[VT100Vars->cursorColumn] ^ 1;
      if (VT100Vars->tabs[VT100Vars->cursorColumn] == '\0') {
        device_send_byte(CON,' ');
      }
      else {
        device_send_byte(CON,'T');
      }
      LINEA_get_cursor_position();
      v_curaddress(VT100Vars->vdi_vhandle,VT100Vars->cursorLine,VT100Vars->cursorColumn + -1);
      break;
    case 0xfa45c0:
      for (i = 0; i < 0x51; i = i + 1) {
        VT100Vars->tabs[i] = 0;
      }
      LINEA_get_cursor_position();
      print_string("\x1bl");
      v_curaddress(VT100Vars->vdi_vhandle,VT100Vars->cursorLine,VT100Vars->cursorColumn);
      break;
    case 0xfa4610:
      if (VT100Vars->device == AUX) {
        VT100Vars->device = CON;
      }
      else {
        VT100Vars->device = AUX;
      }
      if (VT100Vars->statusLineEnabled != NO) {
        print_online_status();
      }
      break;
    case 0xfa464c:
      setup_mode_b_flags();
      if (VT100Vars->exitSetupMode_A == NO) {
        setup_mode_draw_tabs();
      }
      break;
    case 0xfa4664:
      VT52_send_esc_j_save_cursor_position();
      v_curaddress(VT100Vars->vdi_vhandle,22,1);
      print_string("NOT SUPPORTED IN THIS VERSION");
      VT52_send_esc_k_restore_cursor_position();
      break;
    case 0xfa4694:
      VT100Vars->resetEmulator = YES;
      VT100Vars->exitSetupMode_A = YES;
      break;
    case 0xfa46b0:
      if ((VT100Vars->keyASCII == 'S') || (VT100Vars->keyASCII == '\x13')) {
        save_settings(SAVE_MODE_SETUP_MODE_A,(short *)&eraseLineFlag);
      }
      break;
    case 0xfa46dc:
      if ((VT100Vars->keyASCII == 'R') || (VT100Vars->keyASCII == '\x12')) {
        load_settings();
      }
      VT100Vars->exitSetupMode_A = YES;
    }
    if (VT100Vars->exitSetupMode_A != NO) {
      return;
    }
  } while( true );
}



void setup_mode_b_flags(void)

{
  long *plVar1;
  byte bVar3;
  long lVar2;
  short i;
  int *piVar4;
  short local_8 [2];
  VT100VarStruct *vars;
  
  vars = VT100Vars;
  local_8[0] = 0;
  VT52_send_esc_E_clear_screen();
  vars->vt100_font = VT100_FONT_DOUBLE_HEIGHT_TOP_HALF;
  display_setup_mode_X('B');
  vars->vt100_font = VT100_FONT_DOUBLE_HEIGHT_BOTTOM_HALF;
  display_setup_mode_X('B');
  setup_mode_to_exit_press_help();
  v_curaddress(vars->vdi_vhandle,24,1);
  for (i = 0; i < 5; i = i + 1) {
    device_send_byte(CON,(char)i + '1');
    LINEA_get_cursor_position();
    v_curaddress(vars->vdi_vhandle,vars->cursorLine,vars->cursorColumn + 7);
  }
  VT52_send_esc_p_reverse_video();
  v_curaddress(vars->vdi_vhandle,24,3);
  device_send_byte(CON,vars->smoothScrolling + '0');
  device_send_byte(CON,vars->autorepeat + '0');
  device_send_byte(CON,vars->lightBackground + '0');
  device_send_byte(CON,vars->blinkingCursor + '0');
  v_curaddress(vars->vdi_vhandle,24,11);
  device_send_byte(CON,vars->marginBellOn + '0');
  device_send_byte(CON,vars->keyclickOn + '0');
  device_send_byte(CON,vars->VT100Mode + '0');
  device_send_byte(CON,vars->autoXONOFF + '0');
  v_curaddress(vars->vdi_vhandle,24,19);
  device_send_byte(CON,vars->englishPound + '0');
  device_send_byte(CON,vars->wraparoundOn + '0');
  device_send_byte(CON,vars->newlineOn + '0');
  device_send_byte(CON,vars->interlaceMode + '0');
  v_curaddress(vars->vdi_vhandle,24,27);
  device_send_byte(CON,vars->evenParity + '0');
  device_send_byte(CON,vars->parityEnabled + '0');
  device_send_byte(CON,vars->eightBits + '0');
  device_send_byte(CON,vars->powerSwitching + '0');
  v_curaddress(vars->vdi_vhandle,24,35);
  device_send_byte(CON,vars->controlCharactersVisible + '0');
  device_send_byte(CON,vars->statusLineEnabled + '0');
  device_send_byte(CON,vars->bufferCaptureFlag + '0');
  device_send_byte(CON,vars->fastScrolling + '0');
  VT52_send_esc_p_reverse_video();
  print_baudrate();
  v_curaddress(vars->vdi_vhandle,23,1);
  vars->exitSetupMode_B = NO;
  do {
    read_keyboard();
    if (local_8[0] != 0) {
      erase_line();
      local_8[0] = 0;
    }
    i = 19;
    plVar1 = LONG_ARRAY_00fa7792;
    do {
      piVar4 = plVar1;
      if ((int)(short)(char)vars->keyScancode == *piVar4) break;
      i = i + -1;
      plVar1 = piVar4 + 1;
    } while (i != -1);
                    // WARNING: Switch is manually overridden
    switch(piVar4[0x14]) {
    case 0xfa4a16:
      vars->quitTerminal = YES;
    case 0xfa4a1c:
      vars->exitSetupMode_A = YES;
      vars->exitSetupMode_B = YES;
      break;
    case 0xfa4a2c:
      VT52_send_esc_j_save_cursor_position();
      v_curaddress(vars->vdi_vhandle,22,1);
      print_string("USE THE MONITOR CONTROLS                    ");
      local_8[0] = 1;
      VT52_send_esc_k_restore_cursor_position();
      break;
    case 0xfa4a5c:
      VT52_send_esc_D_cursor_left();
      break;
    case 0xfa4a64:
      VT52_send_esc_C_cursor_right();
      break;
    case 0xfa4a6c:
      device_send_byte(CON,'\r');
      break;
    case 0xfa4a7e:
      VT100_next_tab();
      break;
    case 0xfa4a86:
      if (vars->device == AUX) {
        vars->device = CON;
        xbios(0x1e,0x10);
      }
      else {
        vars->device = AUX;
        xbios(0x1d,0xef);
      }
      break;
    case 0xfa4ac0:
      setup_mode_c_function_keys();
      v_curaddress(vars->vdi_vhandle,23,1);
      break;
    case 0xfa4adc:
      LINEA_get_cursor_position();
      v_curaddress(vars->vdi_vhandle,vars->cursorLine + 1,vars->cursorColumn);
      VT52_send_esc_p_reverse_video();
      if (false) {
switchD_00fa51e0_caseD_7:
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,vars->cursorColumn);
      }
      else {
        switch(vars->cursorColumn) {
        case 3:
          vars->smoothScrolling = vars->smoothScrolling ^ 1;
          if (vars->smoothScrolling == NO) {
            VT100_ResetModes(4);
          }
          else {
            VT100_SetModes(4);
          }
          device_send_byte(CON,vars->smoothScrolling + '0');
          v_curaddress(vars->vdi_vhandle,vars->cursorLine,3);
          break;
        case 4:
          vars->autorepeat = vars->autorepeat ^ 1;
          if (vars->autorepeat == NO) {
            VT100_ResetModes(8);
          }
          else {
            VT100_SetModes(8);
          }
          device_send_byte(CON,vars->autorepeat + '0');
          v_curaddress(vars->vdi_vhandle,vars->cursorLine,4);
          break;
        case 5:
          vars->lightBackground = vars->lightBackground ^ 1;
          if (vars->lightBackground == NO) {
            VT100_ResetModes(5);
          }
          else {
            VT100_SetModes(5);
          }
          device_send_byte(CON,vars->lightBackground + '0');
          v_curaddress(vars->vdi_vhandle,vars->cursorLine,5);
          break;
        case 6:
          vars->blinkingCursor = YES;
          device_send_byte(CON,vars->blinkingCursor + '0');
          v_curaddress(vars->vdi_vhandle,vars->cursorLine,6);
          break;
        default:
          goto switchD_00fa51e0_caseD_7;
        case 0xb:
          gemdos(0x20,0);
          bVar3 = read_byte(&conterm);
          vars->marginBellOn = vars->marginBellOn ^ 1;
          if (vars->marginBellOn == NO) {
            bVar3 = bVar3 & 3;
          }
          else {
            bVar3 = bVar3 | 4;
          }
          write_byte(&conterm,bVar3);
          gemdos(0x20);
          device_send_byte(CON,vars->marginBellOn + '0');
          v_curaddress(vars->vdi_vhandle,vars->cursorLine,11);
          break;
        case 0xc:
          gemdos(0x20,0);
          bVar3 = read_byte(&conterm);
          vars->keyclickOn = vars->keyclickOn ^ 1;
          if (vars->keyclickOn == NO) {
            bVar3 = bVar3 & 6;
          }
          else {
            bVar3 = bVar3 | 1;
          }
          write_byte(&conterm,bVar3);
          gemdos(0x20);
          device_send_byte(CON,vars->keyclickOn + '0');
          v_curaddress(vars->vdi_vhandle,vars->cursorLine,12);
          break;
        case 0xd:
          vars->VT100Mode = vars->VT100Mode ^ 1;
          device_send_byte(CON,vars->VT100Mode + '0');
          v_curaddress(vars->vdi_vhandle,vars->cursorLine,13);
          break;
        case 0xe:
          vars->autoXONOFF = vars->autoXONOFF ^ 1;
          xbios(0xf,-1,(ushort)vars->autoXONOFF,-1,-1,-1);
          VT100Vars->rs232rx_ctr = vars->autoXONOFF;
          device_send_byte(CON,vars->autoXONOFF + '0');
          v_curaddress(vars->vdi_vhandle,vars->cursorLine,14);
          break;
        case 0x13:
          vars->englishPound = vars->englishPound ^ 1;
          device_send_byte(CON,vars->englishPound + '0');
          v_curaddress(vars->vdi_vhandle,vars->cursorLine,19);
          break;
        case 0x14:
          vars->wraparoundOn = vars->wraparoundOn ^ 1;
          device_send_byte(CON,vars->wraparoundOn + '0');
          v_curaddress(vars->vdi_vhandle,vars->cursorLine,20);
          break;
        case 0x15:
          vars->newlineOn = vars->newlineOn ^ 1;
          device_send_byte(CON,vars->newlineOn + '0');
          v_curaddress(vars->vdi_vhandle,vars->cursorLine,21);
          break;
        case 0x1b:
          lVar2 = xbios(0xf,-1,-1,-1,-1,-1);
          vars->rs232Config = (byte)((uint)lVar2 >> 0x18);
          vars->evenParity = vars->evenParity ^ 1;
          if (vars->evenParity == NO) {
            vars->rs232Config = vars->rs232Config & 0xfd;
          }
          else {
            vars->rs232Config = vars->rs232Config | 2;
          }
          xbios(0xf,-1,-1,(ushort)vars->rs232Config,-1,-1);
          device_send_byte(CON,vars->evenParity + '0');
          v_curaddress(vars->vdi_vhandle,vars->cursorLine,27);
          break;
        case 0x1c:
          lVar2 = xbios(0xf,-1,-1,-1,-1,-1);
          vars->rs232Config = (byte)((uint)lVar2 >> 0x18);
          vars->parityEnabled = vars->parityEnabled ^ 1;
          if (vars->parityEnabled == NO) {
            vars->rs232Config = vars->rs232Config & 0xfb;
          }
          else {
            vars->rs232Config = vars->rs232Config | 4;
          }
          xbios(0xf,-1,-1,(ushort)vars->rs232Config,-1,-1);
          device_send_byte(CON,vars->parityEnabled + '0');
          v_curaddress(vars->vdi_vhandle,vars->cursorLine,28);
          break;
        case 0x1d:
          lVar2 = xbios(0xf,-1,-1,-1,-1,-1);
          vars->rs232Config = (byte)((uint)lVar2 >> 0x18);
          vars->eightBits = vars->eightBits ^ 1;
          if (vars->eightBits == NO) {
            vars->rs232Config = vars->rs232Config | 0x60;
          }
          else {
            vars->rs232Config = vars->rs232Config & 0x9f;
          }
          xbios(0xf,-1,-1,(ushort)vars->rs232Config,-1,-1);
          device_send_byte(CON,vars->eightBits + '0');
          v_curaddress(vars->vdi_vhandle,vars->cursorLine,29);
          break;
        case 0x23:
          vars->controlCharactersVisible = vars->controlCharactersVisible ^ 1;
          device_send_byte(CON,vars->controlCharactersVisible + '0');
          v_curaddress(vars->vdi_vhandle,vars->cursorLine,35);
          break;
        case 0x24:
          vars->statusLineEnabled = vars->statusLineEnabled ^ 1;
          if (vars->statusLineEnabled == NO) {
            erase_status_line();
          }
          else {
            print_online_status_and_time();
          }
          v_curaddress(vars->vdi_vhandle,24,36);
          VT52_send_esc_p_reverse_video();
          device_send_byte(CON,vars->statusLineEnabled + '0');
          v_curaddress(vars->vdi_vhandle,vars->cursorLine,36);
          break;
        case 0x25:
          if (VT100Vars->save_nflops == 0) {
            VT52_send_esc_p_reverse_video();
            VT52_send_esc_j_save_cursor_position();
            v_curaddress(vars->vdi_vhandle,22,1);
            print_string("No Disk Drives Attached");
            local_8[0] = 1;
            VT52_send_esc_k_restore_cursor_position();
            v_curaddress(vars->vdi_vhandle,vars->cursorLine,vars->cursorColumn);
          }
          else {
            vars->bufferCaptureFlag = vars->bufferCaptureFlag ^ 1;
            device_send_byte(CON,vars->bufferCaptureFlag + '0');
            v_curaddress(vars->vdi_vhandle,vars->cursorLine,37);
          }
          break;
        case 0x26:
          vars->fastScrolling = vars->fastScrolling ^ 1;
          if (vars->fastScrolling == NO) {
            vars->internalFastScrollingFlag = NO;
          }
          else {
            vars->internalFastScrollingFlag = YES;
          }
          device_send_byte(CON,vars->fastScrolling + '0');
          v_curaddress(vars->vdi_vhandle,vars->cursorLine,38);
        }
      }
      VT52_send_esc_p_reverse_video();
      break;
    case 0xfa51ea:
      set_baudrate();
      print_baudrate();
      v_curaddress(vars->vdi_vhandle,23,1);
      break;
    case 0xfa520a:
      vars->resetEmulator = YES;
      vars->exitSetupMode_A = YES;
      vars->exitSetupMode_B = YES;
      break;
    case 0xfa5220:
      if ((vars->keyASCII == 'S') || (vars->keyASCII == '\x13')) {
        save_settings(SAVE_MODE_SETUP_MODE_B,local_8);
      }
      break;
    case 0xfa5242:
      if ((vars->keyASCII == 'R') || (vars->keyASCII == '\x12')) {
        load_settings();
      }
      vars->exitSetupMode_A = YES;
      vars->exitSetupMode_B = YES;
      break;
    case 0xfa5264:
      if (vars->keyASCII == 'A') {
        v_curaddress(vars->vdi_vhandle,23,1);
        print_string("A");
        enter_answer_back_message(vars->answerBackMessage);
        print_string("\x1bl");
      }
    }
    LINEA_get_cursor_position();
    VT52_send_esc_K_erase_to_end_of_line();
    print_string("\x1bo");
    if (true) {
      switch(vars->cursorColumn) {
      case 3:
        if (vars->smoothScrolling == NO) {
          print_string(" jump scrolling");
        }
        else {
          print_string(" smooth scrolling");
        }
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,3);
        break;
      case 4:
        if (vars->autorepeat == NO) {
          print_string(" no repeat");
        }
        else {
          print_string(" auto repeat");
        }
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,4);
        break;
      case 5:
        if (vars->lightBackground == NO) {
          print_string(" dark background");
        }
        else {
          print_string(" light background");
        }
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,5);
        break;
      case 6:
        print_string(" Block shape only -- Underline not supported");
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,6);
        break;
      case 0xb:
        if (vars->marginBellOn == NO) {
          print_string(" margin bell off");
        }
        else {
          print_string(" margin bell on");
        }
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,11);
        break;
      case 0xc:
        if (vars->keyclickOn == NO) {
          print_string(" keyclick off");
        }
        else {
          print_string(" keyclick on");
        }
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,12);
        break;
      case 0xd:
        if (vars->VT100Mode == NO) {
          print_string(" VT52 mode");
        }
        else {
          print_string(" VT100 mode");
        }
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,13);
        break;
      case 0xe:
        if (vars->autoXONOFF == NO) {
          print_string(" no XON/XOFF");
        }
        else {
          print_string(" auto XON/XOFF");
        }
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,14);
        break;
      case 0x13:
        if (vars->englishPound == NO) {
          print_string(" AMERICAN pound");
        }
        else {
          print_string(" ENGLISH pound");
        }
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,19);
        break;
      case 0x14:
        if (vars->wraparoundOn == NO) {
          print_string(" wraparound off");
        }
        else {
          print_string(" wraparound on");
        }
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,20);
        break;
      case 0x15:
        if (vars->newlineOn == NO) {
          print_string(" newline off");
        }
        else {
          print_string(" newline on");
        }
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,21);
        break;
      case 0x16:
        print_string(" non-interlaced always!");
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,22);
        break;
      case 0x1b:
        if (vars->evenParity == NO) {
          print_string("  odd parity");
        }
        else {
          print_string(" even parity");
        }
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,27);
        break;
      case 0x1c:
        if (vars->parityEnabled == NO) {
          print_string(" parity disabled/none");
        }
        else {
          print_string(" parity enabled");
        }
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,28);
        break;
      case 0x1d:
        if (vars->eightBits == NO) {
          print_string(" 7 bits per character");
        }
        else {
          print_string(" 8 bits per character");
        }
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,29);
        break;
      case 0x1e:
        print_string(" Power switching not necessary!");
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,30);
        break;
      case 0x23:
        if (vars->controlCharactersVisible == NO) {
          print_string(" Control characters executed");
        }
        else {
          print_string(" Control characters visible");
        }
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,35);
        break;
      case 0x24:
        if (vars->statusLineEnabled == NO) {
          print_string(" Status line disabled");
        }
        else {
          print_string(" Status line enabled");
        }
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,36);
        break;
      case 0x25:
        if (vars->bufferCaptureFlag == NO) {
          print_string(" Buffer capture/release disabled");
        }
        else {
          print_string(" Buffer capture/release enabled");
        }
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,37);
        break;
      case 0x26:
        if (vars->fastScrolling == NO) {
          print_string(" Slow Scrolling");
        }
        else {
          print_string(" Fast Scrolling");
        }
        v_curaddress(vars->vdi_vhandle,vars->cursorLine,38);
      }
    }
    if (vars->exitSetupMode_B != NO) {
      return;
    }
  } while( true );
}



void erase_line(void)

{
  VT52_send_esc_j_save_cursor_position();
  v_curaddress(VT100Vars->vdi_vhandle,22,1);
  print_string("                                           ");
  VT52_send_esc_k_restore_cursor_position();
  return;
}



void setup_mode_c_function_keys(void)

{
  long *plVar1;
  short fkey;
  int *piVar2;
  
  VT52_send_esc_E_clear_screen();
  VT100Vars->vt100_font = VT100_FONT_DOUBLE_HEIGHT_TOP_HALF;
  display_setup_mode_X('C');
  VT100Vars->vt100_font = VT100_FONT_DOUBLE_HEIGHT_BOTTOM_HALF;
  display_setup_mode_X('C');
  setup_mode_to_exit_press_help();
  VT100Vars->exitSetupMode_C = NO;
  v_curaddress(VT100Vars->vdi_vhandle,4,1);
  print_string("FUNCTION KEY DEFINITIONS");
  for (fkey = 0; fkey < 9; fkey = fkey + 1) {
    v_curaddress(VT100Vars->vdi_vhandle,fkey + 5,1);
    VT52_send_esc_p_reverse_video();
    print_string(" F");
    print_char_width((char)fkey + '1');
    print_string(": ");
    VT52_send_esc_p_reverse_video();
    print_with_ctrl_chars(VT100Vars->fkeyTable + (short)(fkey << 6));
  }
  for (fkey = 0; fkey < 10; fkey = fkey + 1) {
    v_curaddress(VT100Vars->vdi_vhandle,fkey + 14,1);
    VT52_send_esc_p_reverse_video();
    print_string("F1");
    print_char_width((char)fkey + '0');
    print_string(": ");
    VT52_send_esc_p_reverse_video();
    print_with_ctrl_chars(VT100Vars->fkeyTable + (short)((fkey + 9) * 0x40));
  }
  v_curaddress(VT100Vars->vdi_vhandle,24,1);
  VT52_send_esc_p_reverse_video();
  print_string("F20: ");
  VT52_send_esc_p_reverse_video();
  print_with_ctrl_chars(VT100Vars->fkeyTable[0x3c] + 0x10);
  v_curaddress(VT100Vars->vdi_vhandle,5,6);
  do {
    read_keyboard();
    fkey = 9;
    plVar1 = LONG_ARRAY_00fa78c2;
    do {
      piVar2 = plVar1;
      if ((int)(short)(char)VT100Vars->keyScancode == *piVar2) break;
      fkey = fkey + -1;
      plVar1 = piVar2 + 1;
    } while (fkey != -1);
                    // WARNING: Switch is manually overridden
    switch(piVar2[10]) {
    case 0xfa58a6:
      VT100Vars->quitTerminal = YES;
    case 0xfa58b2:
      setup_mode_exit();
      break;
    case 0xfa58ba:
      LINEA_get_cursor_position();
      if (5 < VT100Vars->cursorLine) {
        VT52_send_esc_A_cursor_up();
      }
      break;
    case 0xfa58d4:
      LINEA_get_cursor_position();
      if (VT100Vars->cursorLine < 0x18) {
        VT52_send_esc_B_cursor_down();
      }
      break;
    case 0xfa58ee:
      VT100Vars->exitSetupMode_B = YES;
      VT100Vars->exitSetupMode_C = YES;
      break;
    case 0xfa590a:
      VT100Vars->resetEmulator = YES;
      setup_mode_exit();
      break;
    case 0xfa591e:
      if ((VT100Vars->keyASCII == 'S') || (VT100Vars->keyASCII == '\x13')) {
        save_settings(SAVE_MODE_SETUP_MODE_C);
      }
      break;
    case 0xfa5946:
      if ((VT100Vars->keyASCII == 'R') || (VT100Vars->keyASCII == '\x12')) {
        load_settings();
      }
      setup_mode_exit();
      break;
    case 0xfa596e:
      if (VT100Vars->keyASCII == 'A') {
        LINEA_get_cursor_position();
        VT52_send_esc_K_erase_to_end_of_line();
        VT100Vars->field44_0x674 = VT100Vars->cursorLine + -5;
        enter_answer_back_message(VT100Vars->fkeyTable + (short)(VT100Vars->field44_0x674 << 6));
        v_curaddress(VT100Vars->vdi_vhandle,VT100Vars->cursorLine,6);
        VT52_send_esc_K_erase_to_end_of_line();
        print_with_ctrl_chars(VT100Vars->fkeyTable + (short)(VT100Vars->field44_0x674 << 6));
        v_curaddress(VT100Vars->vdi_vhandle,VT100Vars->cursorLine,6);
      }
    }
    if (VT100Vars->exitSetupMode_C != NO) {
      return;
    }
  } while( true );
}



void setup_mode_draw_tabs(void)

{
  short i;
  
  VT52_send_esc_E_clear_screen();
  VT100Vars->vt100_font = VT100_FONT_DOUBLE_HEIGHT_TOP_HALF;
  display_setup_mode_X('A');
  VT100Vars->vt100_font = VT100_FONT_DOUBLE_HEIGHT_BOTTOM_HALF;
  display_setup_mode_X('A');
  setup_mode_to_exit_press_help();
  v_curaddress(VT100Vars->vdi_vhandle,23,1);
  for (i = 1; i < 81; i = i + 1) {
    if (VT100Vars->tabs[i] != 0) {
      v_curaddress(VT100Vars->vdi_vhandle,23,i);
      device_send_byte(CON,'T');
    }
  }
  v_curaddress(VT100Vars->vdi_vhandle,24,1);
  for (i = 0; i < 4; i = i + 1) {
    VT52_send_esc_p_reverse_video();
    print_123567890();
    VT52_send_esc_p_reverse_video();
    print_123567890();
  }
  VT52_send_esc_p_reverse_video();
  v_curaddress(VT100Vars->vdi_vhandle,23,1);
  return;
}



void print_123567890(void)

{
  char ch;
  
  for (ch = '1'; ch < ':'; ch = ch + 1) {
    device_send_byte(CON,ch);
  }
  device_send_byte(CON,'0');
  return;
}



void display_setup_mode_X(char setupMode)

{
  LINEA_set_monospace_font();
  print_string("SET-UP ");
  print_char_width(setupMode);
  device_send_byte(CON,'\r');
  VT100_cursor_down_scroll();
  return;
}



void setup_mode_to_exit_press_help(void)

{
  VT100Vars->vt100_font = VT100_FONT_DOUBLE_WIDTH_SINGLE_HEIGHT;
  LINEA_set_monospace_font();
  print_string("TO EXIT PRESS \'HELP\'");
  VT100Vars->vt100_font = VT100_FONT_SINGLE_WIDTH_SINGLE_HEIGHT;
  LINEA_set_monospace_font();
  return;
}



void set_baudrate(void)

{
  void *saveSSP;
  byte bVar1;
  
  if (VT100Vars->baudRate == B19200) {
    VT100Vars->baudRate = B50;
  }
  else {
    VT100Vars->baudRate = VT100Vars->baudRate + ~B19200;
  }
  xbios(0xf,(short)(char)VT100Vars->baudRate,-1,-1,-1,-1,-1);
  if ((VT100Vars->baudRate == B75) || (VT100Vars->baudRate == B50)) {
    saveSSP = gemdos(0x20,(void *)0x0);
    bVar1 = read_byte(&MFP_TIMER_CD_CTRL);
    write_byte(&MFP_TIMER_CD_CTRL,bVar1 & 0xf0 | 2);
    if (VT100Vars->baudRate == B50) {
      write_byte(&MFP_TIMER_D_DATA,0x9a);
    }
    else {
      write_byte(&MFP_TIMER_D_DATA,0x66);
    }
    gemdos(0x20,saveSSP);
  }
  return;
}



void print_baudrate(void)

{
  VT52_send_esc_j_save_cursor_position();
  v_curaddress(VT100Vars->vdi_vhandle,24,45);
  print_string("BAUD RATE = ");
  print_string("19200" + (short)(char)VT100Vars->baudRate * 6);
  VT52_send_esc_k_restore_cursor_position();
  return;
}



void save_settings(SAVE_MODE mode,short *ret)

{
  short sVar3;
  uint uVar1;
  long lVar2;
  SETTINGS settings;
  short fhandle;
  short local_8;
  short i;
  VT100VarStruct *vars;
  
  vars = VT100Vars;
  if (PatchMemoryVars == (PATCHMEM *)0x0) {
    lVar2 = gemdos(0x3c,"ST_TERM.OPT",0);
    fhandle = (short)lVar2;
  }
  else if (VT100Vars->save_nflops != 0) {
    sVar3 = gemdos(0x19);
    uVar1 = gemdos(0xe,sVar3);
    if ((uVar1 & 4) != 0) {
      gemdos(0xe,2);
    }
    gemdos(0x3b,"\\");
    lVar2 = gemdos(0x3c,"ST_TERM.OPT",0);
    fhandle = (short)lVar2;
    if (fhandle < 0) {
      gemdos(0xe,0);
      gemdos(0x3b,"\\");
      fhandle = gemdos(0x3c,"ST_TERM.OPT",0);
    }
  }
  if ((fhandle < 0) || (VT100Vars->save_nflops == 0)) {
    if (mode != SAVE_MODE_SETUP_MODE_C) {
      VT52_send_esc_j_save_cursor_position();
      v_curaddress(VT100Vars->vdi_vhandle,22,1);
      print_string("Parameter \"Save\" procedure not completed!\r\n");
      *ret = 1;
      VT52_send_esc_k_restore_cursor_position();
    }
  }
  else {
    settings.smoothScrolling = vars->smoothScrolling;
    settings.autorepeat = vars->autorepeat;
    settings.lightBackground = vars->lightBackground;
    settings.blinkingCursor = vars->blinkingCursor;
    settings.marginBellOn = vars->marginBellOn;
    settings.keyclickOn = vars->keyclickOn;
    settings.VT100Mode = vars->VT100Mode;
    settings.autoXONOFF = vars->autoXONOFF;
    settings.englishPound = vars->englishPound;
    settings.wraparoundOn = vars->wraparoundOn;
    settings.newlineOn = vars->newlineOn;
    settings.interlaceMode = vars->interlaceMode;
    settings.evenParity = vars->evenParity;
    settings.parityEnabled = vars->parityEnabled;
    settings.eightBits = vars->eightBits;
    settings.powerSwitching = vars->powerSwitching;
    settings.baudRate = vars->baudRate;
    settings.controlCharactersVisible = vars->controlCharactersVisible;
    settings.statusLineEnabled = vars->statusLineEnabled;
    settings.bufferCaptureFlag = vars->bufferCaptureFlag;
    settings.fastScrolling = vars->fastScrolling;
    for (i = 0; i < 20; i = i + 1) {
      settings.answerBackMessage[i] = vars->answerBackMessage[i];
    }
    for (i = 0; i < 81; i = i + 1) {
      settings.tabs[i] = vars->tabs[i];
    }
    for (local_8 = 0; local_8 < 20; local_8 = local_8 + 1) {
      for (i = 0; i < 64; i = i + 1) {
        settings.fkeyTable[(int)i + (int)(short)(local_8 << 6)] = vars->fkeyTable[(int)i + (int)(short)(local_8 << 6)];
      }
    }
    gemdos(0x40,fhandle,0x57a,&settings);
    gemdos(0x3e,fhandle);
  }
  return;
}



void print_time(void)

{
  ushort uVar1;
  long lVar2;
  char str [80];
  
  lVar2 = gemdos(0x2c);
  uVar1 = (ushort)lVar2;
  str[0] = (char)((uint)(int)(short)((short)uVar1 >> 11 & 0x1f) / 10) + '0';
  str[1] = (char)((uint)(int)(short)((short)uVar1 >> 11 & 0x1f) % 10) + '0';
  str[2] = ':';
  str[3] = (char)((uint)(int)(short)((short)uVar1 >> 5 & 0x3f) / 10) + '0';
  str[4] = (char)((uint)(int)(short)((short)uVar1 >> 5 & 0x3f) % 10) + '0';
  str[5] = ':';
  str[6] = (char)((ushort)((uVar1 & 0x1f) << 1) / 10) + '0';
  str[7] = (char)((uint)(int)(short)((uVar1 & 0x1f) << 1) % 10) + '0';
  str[8] = '\0';
  if (VT100Vars->bufferCaptureFlag == NO) {
    strcat(str,"      Buffer Capture OFF                     ");
  }
  else {
    strcat(str,"      Buffer Capture ON                      ");
  }
  LINEA_Text_block_transfer
            (VT100Vars->character_cell_height / 2,str,VT100Vars->character_cell_width * 27,(VT100Vars->height - VT100Vars->character_cell_height) + 1,VT100Vars->linea,VT100Vars->fontHeader);
  VT100Vars->timeRedrawCounter = 24;
  return;
}



void strcat(char *destination,char *source)

{
  short i;
  short pos;
  char ch;
  
  i = 0;
  for (pos = 0; destination[pos] != 0; pos = pos + 1) {
  }
  do {
    ch = source[i];
    destination[pos] = ch;
    i = i + 1;
    pos = pos + 1;
  } while (ch != 0);
  return;
}



void print_online_status(void)

{
  int16_t rect [4];
  short i;
  
  if (VT100Vars->device == AUX) {
    LINEA_Text_block_transfer(VT100Vars->character_cell_height / 2,"ONLINE    L1  L2  L3  L4    ",0,(VT100Vars->height - VT100Vars->character_cell_height) + 1,VT100Vars->linea,VT100Vars->fontHeader);
  }
  else {
    LINEA_Text_block_transfer(VT100Vars->character_cell_height / 2,"LOCAL     L1  L2  L3  L4    ",0,(VT100Vars->height - VT100Vars->character_cell_height) + 1,VT100Vars->linea,VT100Vars->fontHeader);
  }
  for (i = 0; i < 4; i = i + 1) {
    if (VT100Vars->l1_l2_l3_l4[i] != NO) {
      vswr_mode(VT100Vars->vdi_vhandle,3);
      rect[0] = VT100Vars->character_cell_width * 9 + VT100Vars->character_cell_width * i * 4;
      rect[1] = (VT100Vars->height - VT100Vars->character_cell_height) + 1;
      rect[2] = VT100Vars->character_cell_width * 4 + rect[0];
      rect[3] = VT100Vars->height;
      vr_recfl(VT100Vars->vdi_vhandle,rect);
      vswr_mode(VT100Vars->vdi_vhandle,1);
    }
  }
  return;
}



void enter_answer_back_message(char *answerBackMessage)

{
  byte ch_00;
  long b;
  byte ch;
  short i;
  
  print_string("= ");
  b = device_get_byte(CON);
  ch_00 = (byte)b & 0x7f;
  device_send_byte(CON,ch_00);
  for (i = 0; i < 0x40; i = i + 1) {
    b = device_get_byte(CON);
    ch = (byte)b & 0x7f;
    if (ch == ch_00) break;
    answerBackMessage[i] = ch;
    if ((answerBackMessage[i] < ' ') || (answerBackMessage[i] == '\x7f')) {
      VT52_send_esc_p_reverse_video();
      device_send_byte(CON,ch + 0x40);
      VT52_send_esc_p_reverse_video();
    }
    else {
      device_send_byte(CON,answerBackMessage[i]);
    }
  }
  for (; i < 0x40; i = i + 1) {
    answerBackMessage[i] = 0;
  }
  return;
}



void setup_mode_exit(void)

{
  VT100Vars->exitSetupMode_A = YES;
  VT100Vars->exitSetupMode_B = YES;
  VT100Vars->exitSetupMode_C = YES;
  return;
}



void VT100_send_str(char *str)

{
  for (; *str != 0; str = str + 1) {
    if (VT100Vars->device == CON) {
      print_char_width(*str);
    }
    else {
      device_send_byte(VT100Vars->device,*str);
    }
  }
  return;
}



void print_string(char *str)

{
  for (; *str != 0; str = str + 1) {
    print_char_width(*str);
  }
  return;
}



void rs232_send_str(char *str)

{
  for (; *str != 0; str = str + 1) {
    device_send_byte(AUX,*str);
  }
  return;
}



void print_with_ctrl_chars(char *str)

{
  for (; *str != 0; str = str + 1) {
    if ((*str < ' ') || (*str == '\x7f')) {
      VT52_send_esc_p_reverse_video();
      device_send_byte(SCREEN,*str + '@');
      VT52_send_esc_p_reverse_video();
    }
    else {
      device_send_byte(SCREEN,*str);
    }
  }
  return;
}



void print_char_width(char ch)

{
  if (VT100Vars->printWithEsc == YES) {
    if (VT100Vars->vt100_font == VT100_FONT_SINGLE_WIDTH_SINGLE_HEIGHT) {
      device_send_byte(CON,ch);
    }
    else {
      device_send_byte(SCREEN,ch);
      device_send_byte(SCREEN,ch | 0x80);
    }
  }
  else if ((VT100Vars->vt100_font == VT100_FONT_SINGLE_WIDTH_SINGLE_HEIGHT) || (VT100Vars->escDetected != NO)) {
    device_send_byte(CON,ch);
  }
  else {
    device_send_byte(SCREEN,ch);
    device_send_byte(SCREEN,ch | 0x80);
  }
  return;
}



void read_keyboard(void)

{
  long key;
  
  key = device_get_byte(CON);
  VT100Vars->keyKbshift = (byte)((uint)key >> 0x18);
  VT100Vars->keyScancode = (SCANCODE)((uint)key >> 0x10);
  VT100Vars->keyASCII = (char)key;
  return;
}



void get_filename(void)

{
  long lVar1;
  short pos;
  int iVar2;
  undefined2 local_10;
  undefined2 uVar3;
  
  print_string("Enter Filename: ");
  pos = 0;
  do {
    iVar2 = (int)VT100Vars->font8_1_double_width_single_height + pos + -0x5a;
    local_10 = (undefined2)((uint)iVar2 >> 0x10);
    uVar3 = (undefined2)iVar2;
    lVar1 = device_get_byte(CON);
    *(byte *)(CONCAT22(local_10,uVar3) + 0x134) = (byte)lVar1 & 0x7f;
    if ((VT100Vars->filename[pos] < ' ') || (VT100Vars->filename[pos] == '\x7f')) {
      if (((VT100Vars->filename[pos] == '\x7f') || (VT100Vars->filename[pos] == '\b')) && (pos != 0)) {
        device_send_byte(CON,'\b');
        device_send_byte(CON,' ');
        device_send_byte(CON,'\b');
        pos = pos + -1;
      }
    }
    else {
      device_send_byte(CON,VT100Vars->filename[pos]);
      pos = pos + 1;
    }
  } while ((pos < 0x40) && (VT100Vars->filename[pos] != '\r'));
  for (; pos < 0x40; pos = pos + 1) {
    VT100Vars->filename[pos] = 0;
  }
  print_string("\r\n");
  return;
}



void v_opnwk(int16_t *work_in,int16_t *handle,int16_t *work_out)

{
  pblock[1] = work_in;
  pblock[3] = work_out;
  pblock[4] = work_out + 0x2d;
  *contrl_ptr = 1;
  contrl_ptr[1] = 0;
  contrl_ptr[3] = 0xb;
  _crystal();
  *handle = contrl_ptr[6];
  pblock[1] = intin_ptr;
  pblock[3] = intout_ptr;
  pblock[4] = ptsout_ptr;
  pblock[2] = ptsin_ptr;
  return;
}



void v_opnvwk(int16_t *work_in,int16_t *handle,int16_t *work_out)

{
  pblock[1] = work_in;
  pblock[3] = work_out;
  pblock[4] = work_out + 0x2d;
  *contrl_ptr = 100;
  contrl_ptr[1] = 0;
  contrl_ptr[3] = 0xb;
  contrl_ptr[6] = *handle;
  _crystal();
  *handle = contrl_ptr[6];
  pblock[1] = intin_ptr;
  pblock[3] = intout_ptr;
  pblock[4] = ptsout_ptr;
  pblock[2] = ptsin_ptr;
  return;
}



void v_clswk(int16_t handle)

{
  *contrl_ptr = 2;
  contrl_ptr[1] = 0;
  contrl_ptr[3] = 0;
  contrl_ptr[6] = handle;
  _crystal();
  return;
}



void v_clswk(int16_t handle)

{
  *contrl_ptr = 0x65;
  contrl_ptr[1] = 0;
  contrl_ptr[3] = 0;
  contrl_ptr[6] = handle;
  _crystal();
  return;
}



void vst_height(int16_t handle,int16_t height,int16_t *char_width,int16_t *char_height,int16_t *cell_width,int16_t *cell_height)

{
  *ptsin_ptr = 0;
  ptsin_ptr[1] = height;
  *contrl_ptr = 0xc;
  contrl_ptr[1] = 1;
  contrl_ptr[3] = 0;
  contrl_ptr[6] = handle;
  _crystal();
  *char_width = *ptsout_ptr;
  *char_height = ptsout_ptr[1];
  *cell_width = ptsout_ptr[2];
  *cell_height = ptsout_ptr[3];
  return;
}



void v_curaddress(int16_t handle,int16_t row,int16_t column)

{
  *intin_ptr = row;
  intin_ptr[1] = column;
  *contrl_ptr = 5;
  contrl_ptr[1] = 0;
  contrl_ptr[3] = 2;
  contrl_ptr[5] = 0xb;
  contrl_ptr[6] = handle;
  _crystal();
  return;
}



void vro_cpyfm(int16_t handle,int16_t vr_mode,int16_t *pxyarray,MFDB *psrcMFDB,MFDB *pdesMFDB)

{
  *intin_ptr = vr_mode;
  i_ptr2(psrcMFDB);
  i_ptr2(pdesMFDB);
  pblock[2] = pxyarray;
  *contrl_ptr = 0x6d;
  contrl_ptr[1] = 4;
  contrl_ptr[3] = 1;
  contrl_ptr[6] = handle;
  _crystal();
  pblock[2] = ptsin_ptr;
  return;
}



void vqt_attributes(int16_t handle,int16_t *attrib)

{
  pblock[3] = attrib;
  pblock[4] = attrib + 6;
  *contrl_ptr = 0x26;
  contrl_ptr[1] = 0;
  contrl_ptr[3] = 0;
  contrl_ptr[6] = handle;
  _crystal();
  pblock[3] = intout_ptr;
  pblock[4] = ptsout_ptr;
  return;
}



int16_t vsl_color(int16_t handle,int16_t color_index)

{
  *intout_ptr = color_index;
  *contrl_ptr = 0x16;
  contrl_ptr[1] = 0;
  contrl_ptr[3] = 1;
  contrl_ptr[6] = handle;
  _crystal();
  return *intout_ptr;
}



void v_enter_cur(int16_t handle)

{
  *contrl_ptr = 5;
  contrl_ptr[1] = 0;
  contrl_ptr[3] = 0;
  contrl_ptr[5] = 3;
  contrl_ptr[6] = handle;
  _crystal();
  return;
}



void v_eeol(int16_t handle)

{
  *contrl_ptr = 5;
  contrl_ptr[1] = 0;
  contrl_ptr[3] = 0;
  contrl_ptr[5] = 2;
  contrl_ptr[6] = handle;
  _crystal();
  return;
}



void v_hide_c(int16_t handle)

{
  *contrl_ptr = 0x7b;
  contrl_ptr[1] = 0;
  contrl_ptr[3] = 0;
  contrl_ptr[6] = handle;
  _crystal();
  return;
}



void v_show_c(int16_t handle,int16_t reset)

{
  *intin_ptr = reset;
  *contrl_ptr = 0x7a;
  contrl_ptr[1] = 0;
  contrl_ptr[3] = 1;
  contrl_ptr[6] = handle;
  _crystal();
  return;
}



void vr_recfl(int16_t handle,int16_t *pxyarray)

{
  pblock[2] = pxyarray;
  *contrl_ptr = 0x72;
  contrl_ptr[1] = 2;
  contrl_ptr[3] = 0;
  contrl_ptr[6] = handle;
  _crystal();
  pblock[2] = ptsin_ptr;
  return;
}



void v_gtext(int16_t handle,int16_t x,int16_t y,int8_t *string)

{
  byte bVar1;
  short sVar2;
  short local_6;
  
  *ptsin_ptr = x;
  ptsin_ptr[1] = y;
  local_6 = 0;
  sVar2 = local_6;
  do {
    local_6 = sVar2;
    bVar1 = *string;
    intin_ptr[local_6] = (ushort)bVar1;
    string = string + 1;
    sVar2 = local_6 + 1;
  } while (bVar1 != 0);
  *contrl_ptr = 8;
  contrl_ptr[1] = 1;
  contrl_ptr[3] = local_6;
  contrl_ptr[6] = handle;
  _crystal();
  return;
}



int16_t vswr_mode(int16_t handle,int16_t mode)

{
  *intin_ptr = mode;
  *contrl_ptr = 0x20;
  contrl_ptr[1] = 0;
  contrl_ptr[3] = 1;
  contrl_ptr[6] = handle;
  _crystal();
  return *intout_ptr;
}



void vs_clip(int16_t handle,int16_t clip_flag,int16_t *pxyarray)

{
  pblock[2] = pxyarray;
  *intin_ptr = clip_flag;
  *contrl_ptr = 0x81;
  contrl_ptr[1] = 2;
  contrl_ptr[3] = 1;
  contrl_ptr[6] = handle;
  _crystal();
  pblock[2] = ptsin_ptr;
  return;
}



void font_convert_double_width(byte *inputFont,byte *outputFont,short height)

{
  short bitmask;
  undefined4 unaff_D2;
  uint unaff_D3;
  
  while ((bitmask = 0x80, true && (height = height + -1, height != -1))) {
    while ((true && (bitmask = bitmask + -1, bitmask != -1))) {
      unaff_D2 = CONCAT31((int3)((uint)unaff_D2 >> 8),*inputFont >> 4);
      unaff_D3 = CONCAT31((int3)(unaff_D3 >> 8),*inputFont) & 0xffffff0f;
      outputFont[0x80] = doubleBits[(short)unaff_D3];
      *outputFont = doubleBits[(short)unaff_D2];
      inputFont = inputFont + 1;
      outputFont = outputFont + 1;
    }
    inputFont = inputFont + 0x80;
    outputFont = outputFont + 0x80;
  }
  return;
}



void font_convert_double_height(long *inputFont,long *topHalf,long *bottomHalf,short height)

{
  long lVar1;
  short sVar2;
  ushort uVar3;
  short sVar4;
  
  sVar4 = 1;
  uVar3 = (ushort)height >> 1;
  while( true ) {
    while ((sVar2 = 0x40, true && (uVar3 = uVar3 - 1, uVar3 != 0xffff))) {
      while ((true && (sVar2 = sVar2 + -1, sVar2 != -1))) {
        lVar1 = *inputFont;
        topHalf[0x40] = lVar1;
        *topHalf = lVar1;
        inputFont = inputFont + 1;
        topHalf = topHalf + 1;
      }
      topHalf = topHalf + 0x40;
    }
    if (false) break;
    sVar4 = sVar4 + -1;
    topHalf = bottomHalf;
    uVar3 = (ushort)height >> 1;
    if (sVar4 == -1) {
      return;
    }
  }
  return;
}



void LINEA_Text_block_transfer(short font,char *str,int16_t destX,int16_t destY,LINEA *linea,FONT_HDR **fontHeader)

{
  short fontCharWordOffset;
  uint16_t *fontOffsetTable;
  FONT_HDR *fontAddr;
  
  linea->wrt_mode = 0x10;
  linea->style = 0;
  linea->scale = 0;
  linea->text_fg = 15;
  fontAddr = *(FONT_HDR **)((int)fontHeader + (int)font);
  linea->fbase = fontAddr->dat_table;
  linea->fwidth = 0x100;
  linea->destx = destX;
  linea->desty = destY;
  while( true ) {
    if (*str == 0) break;
    fontOffsetTable = fontAddr->off_table;
    fontCharWordOffset = ((ushort)(byte)*str - fontAddr->first_ade) * 2;
    linea->sourcex = *(int16_t *)((int)fontOffsetTable + (int)fontCharWordOffset);
    linea->delx = *(short *)((int)fontOffsetTable + fontCharWordOffset + 2) - linea->sourcex;
    linea->sourcey = 0;
    linea->dely = fontAddr->form_height;
    Linea_TextBlt(linea);
    str = (char *)((byte *)str + 1);
  }
  return;
}



LINEA * LINEA_Initialization(FONT_HDR **fondHeaders)

{
  LINEA *extraout_A0;
  FONT_HDR *extraout_A1;
  
  Linea_Initialization();
  *fondHeaders = extraout_A1;
  return extraout_A0;
}



void rs232_setup_irqs(void)

{
  (*(code *)&trap_xbios)(0xd,12,rs232_rx_irq);
  (*(code *)&trap_xbios)(0xd,10,rs232_tx_irq);
  return;
}



long REGS rs232rx_has_data(void)

{
  long lVar1;
  
  lVar1 = -1;
  if ((VT100Vars->rs232rx).head == (VT100Vars->rs232rx).tail) {
    lVar1 = 0;
  }
  return lVar1;
}



short rs232_direct_get_byte(void)

{
  short sVar1;
  short sVar2;
  VT100VarStruct *vars;
  
  vars = VT100Vars;
  sVar1 = rs232_charFromBuf(&VT100Vars->rs232rx);
  if (vars->rs232rx_ctr != 0) {
    sVar2 = (vars->rs232rx).head - (vars->rs232rx).tail;
    if (sVar2 < 0) {
      sVar2 = sVar2 + (vars->rs232rx).size;
    }
    if ((sVar2 <= (vars->rs232rx).low) && (vars->rs232rx_highwater != 0)) {
      vars->rs232rx_highwater = 0;
      vars->rs232rx_xonoffc = 0x11;
      rs232_direct_send_byte();
    }
  }
  return sVar1;
}



long REGS rs232_00fa6e68(void)

{
  long ret;
  short sVar1;
  VT100VarStruct *vars;
  
  vars = VT100Vars;
  sVar1 = rs232_next(&VT100Vars->rs232tx,(VT100Vars->rs232tx).head);
  ret = -1;
  if (sVar1 == (vars->rs232tx).tail) {
    ret = 0;
  }
  return ret;
}



long rs232_direct_send_byte(short b)

{
  byte bVar1;
  byte bVar2;
  undefined4 in_D0;
  
  rs232_charToBuf((VT100VarStruct *)&VT100Vars->rs232tx,(byte)b);
  bVar1 = MFP_BASE[44];
  bVar2 = MFP_BASE[44];
  if ((char)bVar1 < '\0') {
    rs232_00fa6f5c(MFP_BASE);
  }
  return CONCAT22((short)((uint)in_D0 >> 0x10),b);
}



void REGS rs232_direct_send_byte(void)

{
  byte bVar1;
  byte bVar2;
  
  bVar1 = MFP_BASE[44];
  bVar2 = MFP_BASE[44];
  if ((char)bVar1 < '\0') {
    rs232_00fa6f5c(MFP_BASE);
  }
  return;
}



void rs232_rx_irq(void)

{
  byte bVar1;
  byte bVar2;
  VT100VarStruct *a0;
  short sVar3;
  
  a0 = VT100Vars;
  bVar1 = MFP_BASE[42];
  VT100Vars->rs232rx_rcv = bVar1;
  bVar1 = MFP_BASE[46];
  if ((a0->rs232rx_ctr & 1) == 0) {
LAB_00fa6ef2:
    sVar3 = rs232_next(&a0->rs232rx,(a0->rs232rx).head);
    if (sVar3 == (a0->rs232rx).tail) goto LAB_00fa6f38;
    rs232_charToBuf(a0,bVar1);
    if (a0->rs232rx_ctr == 0) goto LAB_00fa6f38;
    sVar3 = (a0->rs232rx).head - (a0->rs232rx).tail;
    if (sVar3 < 0) {
      sVar3 = sVar3 + (a0->rs232rx).size;
    }
    if ((sVar3 < (a0->rs232rx).high) || (a0->rs232rx_highwater != 0)) goto LAB_00fa6f38;
    a0->rs232rx_highwater = 0xff;
    a0->rs232rx_xonoffc = 0x13;
  }
  else {
    if (bVar1 == 0x13) {
      a0->rs232rx_xoff = 0xff;
      goto LAB_00fa6f38;
    }
    if (bVar1 != 0x11) goto LAB_00fa6ef2;
    a0->rs232rx_xoff = 0;
  }
  bVar1 = MFP_BASE[44];
  bVar2 = MFP_BASE[44];
  if ((char)bVar1 < 0x0) {
    rs232_00fa6f5c(MFP_BASE);
  }
LAB_00fa6f38:
  bVar1 = MFP_BASE[14];
  bVar1 = MFP_BASE[14];
  MFP_BASE[14] = bVar1 & 0xef;
  return;
}



void rs232_tx_irq(void)

{
  byte bVar1;
  
  rs232_00fa6f5c(MFP_BASE);
  bVar1 = MFP_BASE[14];
  bVar1 = MFP_BASE[14];
  MFP_BASE[14] = bVar1 & 0xfb;
  return;
}



void REGS rs232_00fa6f5c(byte *a2_mfpPtr)

{
  ushort uVar1;
  
  if ((VT100Vars->rs232rx_ctr & VT100Vars->rs232rx_xoff) == 0) {
    uVar1 = (ushort)VT100Vars->rs232rx_xonoffc;
    if (VT100Vars->rs232rx_xonoffc == 0) {
      if ((VT100Vars->rs232tx).head == (VT100Vars->rs232tx).tail) {
        return;
      }
      uVar1 = rs232_charFromBuf(&VT100Vars->rs232tx);
    }
    else {
      VT100Vars->rs232rx_xonoffc = 0;
    }
    do {
    } while (-1 < (char)a2_mfpPtr[0x2c]);
    VT100Vars->rs232rx_wr5 = a2_mfpPtr[0x2c];
    a2_mfpPtr[0x2e] = (byte)uVar1;
  }
  return;
}



void REGS rs232_charToBuf(VT100VarStruct *a0,byte d0)

{
  short sVar1;
  
  sVar1 = rs232_next(&a0->rs232rx,(a0->rs232rx).head);
  do {
  } while (sVar1 == (a0->rs232rx).tail);
  sVar1 = (a0->rs232rx).head;
  (a0->rs232rx).buf[sVar1] = d0;
  sVar1 = rs232_next(&a0->rs232rx,sVar1);
  (a0->rs232rx).head = sVar1;
  return;
}



short REGS rs232_charFromBuf(IOREC *a0)

{
  byte bVar1;
  short sVar2;
  
  do {
    sVar2 = a0->tail;
  } while (sVar2 == a0->head);
  bVar1 = a0->buf[sVar2];
  sVar2 = rs232_next(a0,sVar2);
  a0->tail = sVar2;
  return (short)bVar1;
}



short REGS rs232_next(IOREC *a0,short d1)

{
  short sVar1;
  
  sVar1 = d1 + 1;
  if (a0->size <= sVar1) {
    sVar1 = 0;
  }
  return sVar1;
}


