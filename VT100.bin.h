typedef unsigned char   undefined;

typedef unsigned char    byte;
typedef unsigned char    uchar;
typedef unsigned char    undefined1;
typedef unsigned short    undefined2;
typedef unsigned int    undefined4;
typedef unsigned long long    undefined6;
typedef unsigned long long    undefined8;
typedef unsigned short    ushort;
typedef unsigned short    word;
#define unkbyte9   unsigned long long
#define unkbyte10   unsigned long long
#define unkbyte11   unsigned long long
#define unkbyte12   unsigned long long
#define unkbyte13   unsigned long long
#define unkbyte14   unsigned long long
#define unkbyte15   unsigned long long
#define unkbyte16   unsigned long long

#define unkuint9   unsigned long long
#define unkuint10   unsigned long long
#define unkuint11   unsigned long long
#define unkuint12   unsigned long long
#define unkuint13   unsigned long long
#define unkuint14   unsigned long long
#define unkuint15   unsigned long long
#define unkuint16   unsigned long long

#define unkint9   long long
#define unkint10   long long
#define unkint11   long long
#define unkint12   long long
#define unkint13   long long
#define unkint14   long long
#define unkint15   long long
#define unkint16   long long

#define unkfloat1   float
#define unkfloat2   float
#define unkfloat3   float
#define unkfloat5   double
#define unkfloat6   double
#define unkfloat7   double
#define unkfloat9   long double
#define unkfloat11   long double
#define unkfloat12   long double
#define unkfloat13   long double
#define unkfloat14   long double
#define unkfloat15   long double
#define unkfloat16   long double

#define BADSPACEBASE   void
#define code   void

typedef struct SETTINGS SETTINGS, *PSETTINGS;

typedef enum BOOL {
    NO=0,
    YES=1
} BOOL;

typedef enum BAUDRATE {
    B19200=0,
    B9600=1,
    B4800=2,
    B3600=3,
    B2400=4,
    B2000=5,
    B1800=6,
    B1200=7,
    B600=8,
    B300=9,
    B200=10,
    B150=11,
    B134=12,
    B110=13,
    B75=14,
    B50=15
} BAUDRATE;

struct SETTINGS {
    enum BOOL smoothScrolling;
    enum BOOL autorepeat;
    enum BOOL lightBackground;
    enum BOOL blinkingCursor;
    enum BOOL marginBellOn;
    enum BOOL keyclickOn;
    enum BOOL VT100Mode;
    enum BOOL autoXONOFF;
    enum BOOL englishPound;
    enum BOOL wraparoundOn;
    enum BOOL newlineOn;
    enum BOOL interlaceMode;
    enum BOOL evenParity;
    enum BOOL parityEnabled;
    enum BOOL eightBits;
    enum BOOL powerSwitching;
    enum BAUDRATE baudRate;
    enum BOOL controlCharactersVisible;
    enum BOOL statusLineEnabled;
    enum BOOL bufferCaptureFlag;
    enum BOOL fastScrolling;
    char answerBackMessage[20];
    char tabs[81];
    char fkeyTable[64][20];
};

typedef struct IOREC IOREC, *PIOREC;

struct IOREC {
    byte * buf;
    short size;
    short head;
    short tail;
    short low;
    short high;
};

typedef struct LINEA_neg LINEA_neg, *PLINEA_neg;

typedef int int32_t;

typedef short int16_t;

typedef char int8_t;

typedef ushort uint16_t;

struct LINEA_neg {
    int32_t reserved6;
    void * cur_font;
    int16_t reserved5[23];
    int16_t m_pos_hx;
    int16_t m_pos_hy;
    int16_t m_planes;
    int16_t m_cdb_bg;
    int16_t m_cdb_fg;
    int16_t mask_form[32];
    int16_t inq_tab[45];
    int16_t dev_tab[45];
    int16_t gcurx;
    int16_t gcury;
    int16_t m_hid_ct;
    int16_t mouse_bt;
    int16_t req_col[3][16];
    int16_t siz_tab[15];
    int16_t reserved4[2];
    void * cur_work;
    void * def_font;
    void * font_ring[4];
    int16_t font_count;
    int16_t reserved3[45];
    int8_t cur_ms_stat;
    int8_t reserved2;
    int16_t v_hid_cnt;
    int16_t cur_x;
    int16_t cur_y;
    int8_t cur_flag;
    int8_t mouse_flag;
    int32_t reserved1;
    int16_t v_sav_xy[2];
    int16_t save_len;
    void * save_addr;
    int16_t save_stat;
    int32_t save_area[4][16];
    void * user_tim;
    void * next_tim;
    void * user_but;
    void * user_cur;
    void * user_mot;
    int16_t v_cel_ht;
    int16_t v_cel_mx;
    int16_t v_cel_my;
    int16_t v_cel_wr;
    int16_t v_col_bg;
    int16_t v_col_fg;
    void * v_cur_ad;
    int16_t v_cur_off;
    int16_t v_cur_xy[2];
    int8_t v_period;
    int8_t v_cur_ct;
    void * v_fnt_ad;
    int16_t v_fnt_nd;
    int16_t v_fnt_st;
    int16_t v_fnt_wd;
    int16_t v_rez_hz;
    int16_t * v_off_ad;
    int16_t reserved;
    int16_t v_rez_vt;
    int16_t bytes_lin;
    int16_t v_planes;
    int16_t v_lin_wr;
    int16_t * contrl;
    int16_t * intin;
    int16_t * ptsin;
    int16_t * intout;
    int16_t * ptsout;
    int16_t fg_bp_1;
    int16_t fg_bp_2;
    int16_t fg_bp_3;
    int16_t fg_bp_4;
    int16_t lstlin;
    uint16_t ln_mask;
    int16_t wrt_mode;
    int16_t x1;
    int16_t y1;
    int16_t x2;
    int16_t y2;
    void * patptr;
    uint16_t patmsk;
    int16_t multifill;
    int16_t clip;
    int16_t xmn_clip;
    int16_t ymn_clip;
    int16_t xmx_clip;
    int16_t ymx_clip;
    int16_t xacc_dda;
    int16_t dda_inc;
    int16_t t_sclsts;
    int16_t mono_status;
    int16_t sourcex;
    int16_t sourcey;
    int16_t destx;
    int16_t desty;
    int16_t delx;
    int16_t dely;
    void * fbase;
    int16_t fwidth;
    int16_t style;
    uint16_t litemask;
    uint16_t skewmask;
    int16_t weight;
    int16_t r_off;
    int16_t l_off;
    int16_t scale;
    int16_t chup;
    int16_t text_fg;
    void * scrtchp;
    int16_t scrpt2;
    int16_t text_bg;
    int16_t copy_tran;
    pointer fill_abort;
};

typedef struct FONT_HDR FONT_HDR, *PFONT_HDR;

typedef uchar uint8_t;

struct FONT_HDR {
    int16_t font_id;
    int16_t point;
    int8_t name[32];
    uint16_t first_ade;
    uint16_t last_ade;
    uint16_t top;
    uint16_t ascent;
    uint16_t half;
    uint16_t descent;
    uint16_t bottom;
    uint16_t max_char_width;
    uint16_t max_cell_width;
    uint16_t left_offset;
    uint16_t right_offset;
    uint16_t thicken;
    uint16_t ul_size;
    uint16_t lighten;
    uint16_t skew;
    uint16_t flags;
    uint8_t * hor_table;
    uint16_t * off_table;
    uint16_t * dat_table;
    uint16_t form_width;
    uint16_t form_height;
    void * next_font;
};

typedef enum SCANCODE {
    SCANCODE_ESC=1,
    SCANCODE_1=2,
    SCANCODE_2=3,
    SCANCODE_3=4,
    SCANCODE_4=5,
    SCANCODE_5=6,
    SCANCODE_6=7,
    SCANCODE_7=8,
    SCANCODE_8=9,
    SCANCODE_9=10,
    SCANCODE_0=11,
    SCANCODE_MINUS=12,
    SCANCODE_EQUAL=13,
    SCANCODE_BACKSPACE=14,
    SCANCODE_TAB=15,
    SCANCODE_Q=16,
    SCANCODE_W=17,
    SCANCODE_E=18,
    SCANCODE_R=19,
    SCANCODE_T=20,
    SCANCODE_Y=21,
    SCANCODE_U=22,
    SCANCODE_I=23,
    SCANCODE_O=24,
    SCANCODE_P=25,
    SCANCODE_SBRACKET_OPEN=26,
    SCANCODE_SBRACKET_CLOSE=27,
    SCANCODE_RETURN=28,
    SCANCODE_CONTROL=29,
    SCANCODE_A=30,
    SCANCODE_S=31,
    SCANCODE_D=32,
    SCANCODE_F=33,
    SCANCODE_G=34,
    SCANCODE_H=35,
    SCANCODE_J=36,
    SCANCODE_K=37,
    SCANCODE_L=38,
    SCANCODE_SEMICOLON=39,
    SCANCODE_COMMA=40,
    SCANCODE_HASH=41,
    SCANCODE_LEFT_SHIFT=42,
    SCANCODE_BACKSLASH=43,
    SCANCODE_Z=44,
    SCANCODE_X=45,
    SCANCODE_C=46,
    SCANCODE_V=47,
    SCANCODE_B=48,
    SCANCODE_N=49,
    SCANCODE_M=50,
    SCANCODE_COMMA_2=51,
    SCANCODE_PERIOD=52,
    SCANCODE_SLASH=53,
    SCANCODE_RIGHT_SHIFT=54,
    SCANCODE_NOT_USED=55,
    SCANCODE_ALTERNATE=56,
    SCANCODE_SPACE=57,
    SCANCODE_CAPSLOCK=58,
    SCANCODE_F1=59,
    SCANCODE_F2=60,
    SCANCODE_F3=61,
    SCANCODE_F4=62,
    SCANCODE_F5=63,
    SCANCODE_F6=64,
    SCANCODE_F7=65,
    SCANCODE_F8=66,
    SCANCODE_F9=67,
    SCANCODE_F10=68,
    SCANCODE_UNUSED_69=69,
    SCANCODE_UNUSED_70=70,
    SCANCODE_CLEAR_HOME=71,
    SCANCODE_UP=72,
    SCANCODE_UNUSED_73=73,
    SCANCODE_NUM_MINUS=74,
    SCANCODE_LEFT=75,
    SCANCODE_ALT_GR=76,
    SCANCODE_RIGHT=77,
    SCANCODE_NUM_PLUS=78,
    SCANCODE_UNUSED_79=79,
    SCANCODE_DOWN=80,
    SCANCODE_UNUSED_81=81,
    SCANCODE_INSERT=82,
    SCANCODE_DELETE=83,
    SCANCODE_SHIFT_F1=84,
    SCANCODE_SHIFT_F2=85,
    SCANCODE_SHIFT_F3=86,
    SCANCODE_SHIFT_F4=87,
    SCANCODE_SHIFT_F5=88,
    SCANCODE_SHIFT_F6=89,
    SCANCODE_SHIFT_F7=90,
    SCANCODE_SHIFT_F8=91,
    SCANCODE_SHIFT_F9=92,
    SCANCODE_SHIFT_F10=93,
    SCANCODE_UNUSED_94=94,
    SCANCODE_UNUSED_95=95,
    SCANCODE_GERMAN_LESS_THAN=96,
    SCANCODE_UNDO=97,
    SCANCODE_HELP=98,
    SCANCODE_NUM_BRACKET_OPEN=99,
    SCANCODE_NUM_BRACKET_CLOSE=100,
    SCANCODE_NUM_DIV=101,
    SCANCODE_NUM_MUL=102,
    SCANCODE_NUM_7=103,
    SCANCODE_NUM_8=104,
    SCANCODE_NUM_9=105,
    SCANCODE_NUM_4=106,
    SCANCODE_NUM_5=107,
    SCANCODE_NUM_6=108,
    SCANCODE_NUM_1=109,
    SCANCODE_NUM_2=110,
    SCANCODE_NUM_3=111,
    SCANCODE_NUM_0=112,
    SCANCODE_NUM_DOT=113,
    SCANCODE_NUM_ENTER=114
} SCANCODE;

typedef struct BASEPAGE BASEPAGE, *PBASEPAGE;

struct BASEPAGE {
    void * p_lowtpa;
    void * p_hitpa;
    void * p_tbase;
    int32_t p_tlen;
    void * p_dbase;
    int32_t p_dlen;
    void * p_bbase;
    int32_t p_blen;
    void * p_dta;
    struct BASEPAGE * p_parent;
    int32_t p_resrvd0;
    int8_t * p_env;
    int8_t p_resrvd1[80];
    int8_t p_cmdlin[128];
};

typedef struct VT100VarStruct VT100VarStruct, *PVT100VarStruct;

typedef struct LINEA LINEA, *PLINEA;

typedef enum SCROLL_MODE {
    SCROLL_MODE_ACTIVE=0,
    SCROLL_MODE_STOP=1,
    SCROLL_MODE_STOP_FOR_BREAK=2
} SCROLL_MODE;

typedef enum BOOLs {
    NO=0,
    YES=1
} BOOLs;

typedef enum VT100_CHARACTER_SET {
    VT100_CHARACTER_SET_A_UK=0,
    VT100_CHARACTER_SET_B_USASCII=1,
    VT100_CHARACTER_SET_0_GRAPHICS_AND_LINE=2,
    VT100_CHARACTER_SET_1=3,
    VT100_CHARACTER_SET_2=4
} VT100_CHARACTER_SET;

typedef enum VT100_FONT {
    VT100_FONT_SINGLE_WIDTH_SINGLE_HEIGHT=0,
    VT100_FONT_DOUBLE_WIDTH_SINGLE_HEIGHT=1,
    VT100_FONT_DOUBLE_HEIGHT_TOP_HALF=2,
    VT100_FONT_DOUBLE_HEIGHT_BOTTOM_HALF=3
} VT100_FONT;

typedef enum VT100_STATE {
    VT100_STATE_ESC=0,
    VT100_STATE_1=1,
    VT100_STATE_ESC_HASH=2,
    VT100_STATE_ESC_OPEN_BRACKET=3,
    VT100_STATE_ESC_CLOSE_BRACKET=4,
    VT100_STATE_ESC_OPEN_SQBRACKET=5
} VT100_STATE;

typedef enum DEVICE {
    PRINTER=0,
    AUX=1,
    CON=2,
    MIDI=3,
    KEYBOARD=4,
    SCREEN=5
} DEVICE;

typedef enum VT100_LINE_CLIPPING {
    VT100_LINE_CLIPPING_NO=0,
    VT100_LINE_CLIPPING_TOP=1,
    VT100_LINE_CLIPPING_BOTTOM=2
} VT100_LINE_CLIPPING;

struct LINEA {
    int16_t v_planes;
    int16_t v_lin_wr;
    int16_t * contrl;
    int16_t * intin;
    int16_t * ptsin;
    int16_t * intout;
    int16_t * ptsout;
    int16_t fg_bp_1;
    int16_t fg_bp_2;
    int16_t fg_bp_3;
    int16_t fg_bp_4;
    int16_t lstlin;
    uint16_t ln_mask;
    int16_t wrt_mode;
    int16_t x1;
    int16_t y1;
    int16_t x2;
    int16_t y2;
    void * patptr;
    uint16_t patmsk;
    int16_t multifill;
    int16_t clip;
    int16_t xmn_clip;
    int16_t ymn_clip;
    int16_t xmx_clip;
    int16_t ymx_clip;
    int16_t xacc_dda;
    int16_t dda_inc;
    int16_t t_sclsts;
    int16_t mono_status;
    int16_t sourcex;
    int16_t sourcey;
    int16_t destx;
    int16_t desty;
    int16_t delx;
    int16_t dely;
    void * fbase;
    int16_t fwidth;
    int16_t style;
    uint16_t litemask;
    uint16_t skewmask;
    int16_t weight;
    int16_t r_off;
    int16_t l_off;
    int16_t scale;
    int16_t chup;
    int16_t text_fg;
    void * scrtchp;
    int16_t scrpt2;
    int16_t text_bg;
    int16_t copy_tran;
    pointer fill_abort;
};

struct VT100VarStruct {
    struct IOREC rs232rx;
    byte rs232rx_rcv;
    byte rs232rx_wr5;
    byte rs232rx_highwater;
    byte rs232rx_xoff;
    byte rs232rx_ctr;
    byte rs232rx_xonoffc;
    struct IOREC rs232tx;
    pointer rs232_rcv_buffer_error_irq;
    pointer rs232_transmit_buffer_error_irq;
    byte * font8_double_width_single_height_ASCII;
    byte * font8_double_width_single_height_GRAPHICS;
    byte * font8_double_width_top_half_ASCII;
    byte * font8_double_width_top_half_GRAPHICS;
    byte * font8_double_width_bottom_half_ASCII;
    byte * font8_double_width_bottom_half_GRAPHICS;
    byte * font16_double_width_single_height_ASCII;
    byte * font16_double_width_single_height_GRAPHICS;
    byte * font16_double_width_top_half_ASCII;
    byte * font16_double_width_top_half_GRAPHICS;
    byte * font16_double_width_bottom_half_ASCII;
    byte * font16_double_width_bottom_half_GRAPHICS;
    byte * font8_1_double_width_single_height[5];
    byte * font8_2_double_height_top_half[5];
    byte * font8_3_double_height_bottom_half[5];
    byte * font16_1_double_width_single_height[5];
    byte * font16_2_double_height_top_half[5];
    byte * font16_3_double_height_bottom_half[5];
    byte * * font_base_8[4];
    byte * * font_base_16[4];
    byte * font8_0_single_width_single_height[5];
    byte * font16_0_single_width_single_height[5];
    struct LINEA * linea;
    byte * * * font_base_table;
    void * linea_v_fnt_ad;
    short linea_v_cel_ht;
    short linea_v_cel_my;
    short linea_v_cel_wr;
    byte timeRedrawCounter;
    enum SCROLL_MODE scrollMode; // Created by retype action
    short RS232_IRQ_count;
    void * rs232BusyIRQ;
    char filename[64]; // Created by retype action
    char fkeyTable[64][20];
    short field44_0x674;
    enum BOOL receiveActive;
    enum BOOL lineAtATimePrinting; // Created by retype action
    enum BOOLs internalFastScrollingFlag;
    enum BOOL field48_0x67a;
    enum BOOL marginBellTriggered;
    pointer vt100_callback_ptr; // Created by retype action
    enum VT100_CHARACTER_SET vt100_character_set_g0;
    enum VT100_CHARACTER_SET vt100_character_set_g1;
    enum VT100_CHARACTER_SET vt100_charater_set_current;
    enum BOOLs vt100_character_set_g0_selected;
    enum BOOLs VT52NumericMode;
    enum VT100_FONT vt100_font;
    enum BOOLs l1_l2_l3_l4[4];
    enum BOOLs charAttr_bold;
    enum BOOLs charAttr_underscore;
    enum BOOLs charAttr_blink;
    enum BOOLs charAttr_reverse;
    int16_t topLine;
    int16_t maxLine; // Created by retype action
    int16_t bottonLine;
    int16_t saveMaxLine;
    short save_maxLine;
    int16_t cursorLine;
    int16_t cursorColumn;
    enum BOOL cursorKeyMode; // Created by retype action
    enum BOOL originMode; // Created by retype action
    enum BOOL unused_0x6ac;
    byte field72_0x6ad;
    enum BOOLs escDetected;
    enum VT100_STATE vt100_state;
    char inputLen;
    char esc_sqbr_buf[129];
    short numberBuf[128];
    short saved_vt100_charater_set_current;
    short saved_unused_0x838;
    enum BOOLs unused_0x838;
    short saved_font;
    short saved_vt100_character_set_g0_selected;
    enum DEVICE device;
    enum BOOL quitTerminal;
    enum BOOL exitSetupMode_A;
    enum BOOL exitSetupMode_B;
    enum BOOL exitSetupMode_C;
    enum BOOL resetEmulator;
    byte keyKbshift; // Created by retype action
    enum SCANCODE keyScancode; // Created by retype action
    char keyASCII; // Created by retype action
    enum VT100_LINE_CLIPPING lineClipping;
    byte field93_0x849;
    int16_t saved_cursorLine;
    int16_t saved_cursorLine2;
    int16_t saved_cursorColumn;
    enum BOOL state_saved_flag;
    byte rs232Config; // Created by retype action
    enum BOOL smoothScrolling; // Created by retype action
    enum BOOL autorepeat; // Created by retype action
    enum BOOL lightBackground; // Created by retype action
    enum BOOL blinkingCursor;
    enum BOOL marginBellOn; // Created by retype action
    enum BOOL keyclickOn; // Created by retype action
    enum BOOL VT100Mode; // Created by retype action
    enum BOOL autoXONOFF; // Created by retype action
    enum BOOL englishPound; // Created by retype action
    enum BOOL wraparoundOn; // Created by retype action
    enum BOOL newlineOn; // Created by retype action
    enum BOOL interlaceMode; // Created by retype action
    enum BOOL evenParity; // Created by retype action
    enum BOOL parityEnabled; // Created by retype action
    enum BOOL eightBits; // Created by retype action
    enum BOOL powerSwitching;
    enum BAUDRATE baudRate;
    enum BOOL controlCharactersVisible; // Created by retype action
    enum BOOL statusLineEnabled; // Created by retype action
    enum BOOL bufferCaptureFlag; // Created by retype action
    enum BOOL fastScrolling; // Created by retype action
    char answerBackMessage[20];
    char tabs[81];
    short character_height;
    short character_width;
    short character_cell_width;
    short character_cell_height;
    int16_t vdi_handle; // Created by retype action
    int16_t vdiOpenFlag;
    int16_t vdi_vhandle; // Created by retype action
    int16_t work_in[11];
    int16_t work_out[67]; // Created by retype action
    uchar * screenMem;
    int16_t width; // Created by retype action
    int16_t height; // Created by retype action
    enum BOOLs transmissionActiveFlag; // Created by retype action
    struct FONT_HDR * * fontHeader; // Created by retype action
    enum BOOL printWithEsc;
    byte save_conterm; // Created by retype action
    short save_nflops;
};

typedef struct PATCHMEM PATCHMEM, *PPATCHMEM;

struct PATCHMEM {
    pointer saved_functionPtr;
    short launchFlag;
    short pexec_mode;
    short field3_0x8;
    short field4_0xa;
    short field5_0xc;
    short field6_0xe;
    long field7_0x10;
    long field8_0x14;
    long field9_0x18;
    short launch_via_init_Flag;
    undefined field11_0x1e;
    undefined field12_0x1f;
    undefined field13_0x20;
    undefined field14_0x21;
    undefined field15_0x22;
    undefined field16_0x23;
    undefined field17_0x24;
    undefined field18_0x25;
    undefined field19_0x26;
    undefined field20_0x27;
};

typedef enum CONTERM {
    CONTERM_KEY_CLICK=1,
    CONTERM_KEY_REPEAT=2,
    CONTERM_SYSTEM_BELL=4,
    CONTERM_KBSHIFT=8
} CONTERM;

typedef enum GEMDOS_FUNCTIONS {
    GEMDOS_Dsetdrv=14,
    GEMDOS_Dsetpath=59,
    GEMDOS_Pexec=75
} GEMDOS_FUNCTIONS;

typedef struct MFDB MFDB, *PMFDB;

struct MFDB {
    void * fd_addr; // Pointer to the start of the memory block
    word fd_w; // Width in pixels
    word fd_h; // Height in pixels
    word fd_wdwidth; // Width of a line in words
    word fd_stand; //  = Device-specific format, 1 = Standard format
    word fd_nplanes; // Number of planes
    word fd_r1;
    word fd_r2;
    word fd_r3;
};

typedef enum SAVE_MODE {
    SAVE_MODE_0=0,
    SAVE_MODE_SETUP_MODE_A=1,
    SAVE_MODE_SETUP_MODE_B=2,
    SAVE_MODE_SETUP_MODE_C=3
} SAVE_MODE;

typedef struct LINEA_neg * v_planes;




undefined8 Linea_Initialization(void);
void Linea_TextBlt(LINEA *linea);
void CA_RUN(BASEPAGE *basepage);
void CA_INIT(void);
void PATCHED_VBL_IRQ(void);
long PATCHED_GEMDOS_TRAP(long param_1,short param_2,...);
void PATCH_NEW_PEXEC(BASEPAGE *basepage);
void app_launcher_app(BASEPAGE *basepage);
void memmove_up(long *src,long *dst,short lines);
void memmove_down(long *src,long *dst,short lines);
void memcpy(byte *src,byte *dst,long len);
long xbios(short code,...);
long xbios_from_IRQ(short code,...);
long bios(short code,...);
long gemdos(short code,...);
long ldivs(long a,long b);
void _crystal(void);
void i_ptr2(void *param_1);
void i_ptr2(void *param_1);
long device_send_byte(DEVICE dev,char ch);
long device_has_data(DEVICE dev);
long device_get_byte(DEVICE dev);
void VT52_send_esc_A_cursor_up(void);
void VT52_send_esc_B_cursor_down(void);
void VT52_send_esc_C_cursor_right(void);
void VT52_send_esc_D_cursor_left(void);
void VT52_send_esc_E_clear_screen(void);
void VT52_send_esc_H_home(void);
void VT52_send_esc_K_erase_to_end_of_line(void);
void VT52_send_esc_Y_direct_cursor_address(short x,short y);
void VT52_send_esc_j_save_cursor_position(void);
void VT52_send_esc_k_restore_cursor_position(void);
void VT52_send_esc_p_reverse_video(void);
void VT52_send_esc_p_reverse_video(void);
void VT52_send_esc_f_cursor_off(void);
void VT52_send_esc_e_cursor_on(void);
void set_maxline_25(void);
void reset_maxline(void);
void erase_status_line(void);
void print_online_status_and_time(void);
void LINEA_get_cursor_position(void);
void LINEA_set_max_cursor_line(void);
void LINEA_set_monospace_font(void);
byte read_byte(byte *addr);
void write_byte(byte *addr,byte val);
void RS232_Busy_IRQ(short param);
void sub_open_vwk(void);
void main(void);
void load_settings(void);
void terminal_keyboard_loop(void);
void VT52_Esc(char ch);
void VT100_Programmable_LEDs(short led);
void VT100_Erase_J(short mode);
void VT100_Erase_K(short mode);
void VT100_Character_Attributes(short mode);
void VT100_Reports(short report);
void VT100_SetModes(short mode);
void VT100_ResetModes(short mode);
void VT100_save_cursor_and_attr(void);
void VT100_restore_cursor_and_attr(void);
short VT100_parse_number(void);
void VT100_process_callback(void);
void VT100_cmd_with_mode(void);
void VT100_print_controlCharacter(char ch);
void VT100_Parser(char ch);
void VT100_next_tab(void);
void VT100_cursor_down_scroll(void);
void VT100_check_line_clipping(void);
void setup_mode_a_tabs(void);
void setup_mode_b_flags(void);
void erase_line(void);
void setup_mode_c_function_keys(void);
void setup_mode_draw_tabs(void);
void print_123567890(void);
void display_setup_mode_X(char setupMode);
void setup_mode_to_exit_press_help(void);
void set_baudrate(void);
void print_baudrate(void);
void save_settings(SAVE_MODE mode,short *ret);
void print_time(void);
void strcat(char *destination,char *source);
void print_online_status(void);
void enter_answer_back_message(char *answerBackMessage);
void setup_mode_exit(void);
void VT100_send_str(char *str);
void print_string(char *str);
void rs232_send_str(char *str);
void print_with_ctrl_chars(char *str);
void print_char_width(char ch);
void read_keyboard(void);
void get_filename(void);
void v_opnwk(int16_t *work_in,int16_t *handle,int16_t *work_out);
void v_opnvwk(int16_t *work_in,int16_t *handle,int16_t *work_out);
void v_clswk(int16_t handle);
void v_clswk(int16_t handle);
void vst_height(int16_t handle,int16_t height,int16_t *char_width,int16_t *char_height,int16_t *cell_width,int16_t *cell_height);
void v_curaddress(int16_t handle,int16_t row,int16_t column);
void vro_cpyfm(int16_t handle,int16_t vr_mode,int16_t *pxyarray,MFDB *psrcMFDB,MFDB *pdesMFDB);
void vqt_attributes(int16_t handle,int16_t *attrib);
int16_t vsl_color(int16_t handle,int16_t color_index);
void v_enter_cur(int16_t handle);
void v_eeol(int16_t handle);
void v_hide_c(int16_t handle);
void v_show_c(int16_t handle,int16_t reset);
void vr_recfl(int16_t handle,int16_t *pxyarray);
void v_gtext(int16_t handle,int16_t x,int16_t y,int8_t *string);
int16_t vswr_mode(int16_t handle,int16_t mode);
void vs_clip(int16_t handle,int16_t clip_flag,int16_t *pxyarray);
void font_convert_double_width(byte *inputFont,byte *outputFont,short height);
void font_convert_double_height(long *inputFont,long *topHalf,long *bottomHalf,short height);
void LINEA_Text_block_transfer(short font,char *str,int16_t destX,int16_t destY,LINEA *linea,FONT_HDR **fontHeader);
LINEA * LINEA_Initialization(FONT_HDR **fondHeaders);
void rs232_setup_irqs(void);
long REGS rs232rx_has_data(void);
short rs232_direct_get_byte(void);
long REGS rs232_00fa6e68(void);
long rs232_direct_send_byte(short b);
void REGS rs232_direct_send_byte(void);
void rs232_rx_irq(void);
void rs232_tx_irq(void);
void REGS rs232_00fa6f5c(byte *a2_mfpPtr);
void REGS rs232_charToBuf(VT100VarStruct *a0,byte d0);
short REGS rs232_charFromBuf(IOREC *a0);
short REGS rs232_next(IOREC *a0,short d1);

