#ifndef QBCORE_RUNTIME_H
#define QBCORE_RUNTIME_H

#include "raylib/include/raylib.h"
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <unordered_map>
#include <variant>

/* Basic types - limit-removing (using modern C types) */
typedef uint8_t qb_byte;
typedef uint8_t qb_uchar;
typedef uint16_t qb_word;
typedef uint32_t qb_dword;
typedef int16_t qb_int16;
typedef int32_t qb_int32;
typedef uint16_t qb_ushort;
typedef uint32_t qb_uint32;
typedef int64_t qb_int64;
typedef uint64_t qb_uint64;
typedef float qb_float;
typedef double qb_double;

/* Variable types */
#define QB_TYPE_IMPLICIT 0  /* Implicitly typed variable */
#define QB_TYPE_I2 1        /* 16 bit signed integer */
#define QB_TYPE_I4 2        /* 32 bit signed integer */
#define QB_TYPE_I8 3        /* 64 bit signed integer (limit-removing) */
#define QB_TYPE_R4 4        /* 32 bit real */
#define QB_TYPE_R8 5        /* 64 bit real */
#define QB_TYPE_STRING 6    /* String (std::string) */
#define QB_TYPE_FIXED_STR 7 /* Fixed length string */
#define QB_TYPE_USER_DEFINED 8 /* User-defined type */

#define QB_TYPE_MAX QB_TYPE_USER_DEFINED

/* Error codes (QBASIC runtime errors) */
#define QB_OK 0
#define QB_ERR_FEATURE_NOT_AVAIL                                                                                                                               \
    1                               /* Feature not available on modern systems                                                                                 \
                                     */
#define QB_ERR_SYNTAX 2             /* Syntax error */
#define QB_ERR_RETURN_NO_GOSUB 3    /* RETURN without GOSUB */
#define QB_ERR_OUT_OF_DATA 4        /* Out of DATA */
#define QB_ERR_ILLEGAL_FC 5         /* Illegal function call */
#define QB_ERR_OVERFLOW 6           /* Overflow */
#define QB_ERR_OUT_OF_MEMORY 7      /* Out of memory */
#define QB_ERR_SUBSCRIPT_RANGE 9    /* Subscript out of range */
#define QB_ERR_DUP_DEF 10           /* Duplicate definition */
#define QB_ERR_DIV_BY_ZERO 11       /* Division by zero */
#define QB_ERR_TYPE_MISMATCH 13     /* Type mismatch */
#define QB_ERR_OUT_OF_STRING 14     /* Out of string space */
#define QB_ERR_STRING_COMPLEX 16    /* String formula too complex */
#define QB_ERR_NO_RESUME 19         /* No RESUME */
#define QB_ERR_RESUME_NO_ERROR 20   /* RESUME without error */
#define QB_ERR_DEVICE_TIMEOUT 24    /* Device timeout */
#define QB_ERR_DEVICE_FAULT 25      /* Device fault */
#define QB_ERR_OUT_OF_PAPER 27      /* Out of paper */
#define QB_ERR_VAR_REQUIRED 40      /* Variable required */
#define QB_ERR_FIELD_OVERFLOW 50    /* FIELD overflow */
#define QB_ERR_INTERNAL 51          /* Internal error */
#define QB_ERR_BAD_FILE_NAME 52     /* Bad file name or number */
#define QB_ERR_FILE_NOT_FOUND 53    /* File not found */
#define QB_ERR_BAD_FILE_MODE 54     /* Bad file mode */
#define QB_ERR_FILE_ALREADY_OPEN 55 /* File already open */
#define QB_ERR_FIELD_ACTIVE 56      /* FIELD statement active */
#define QB_ERR_DEVICE_IO 57         /* Device I/O error */
#define QB_ERR_FILE_EXISTS 58       /* File already exists */
#define QB_ERR_BAD_REC_LEN 59       /* Bad record length */
#define QB_ERR_DISK_FULL 61         /* Disk full */
#define QB_ERR_INPUT_PAST_EOF 62    /* Input past end of file */
#define QB_ERR_BAD_REC_NUM 63       /* Bad record number */
#define QB_ERR_BAD_FILE_NAME2 64    /* Bad file name */
#define QB_ERR_TOO_MANY_FILES 67    /* Too many files */
#define QB_ERR_DEVICE_UNAVAIL 68    /* Device unavailable */
#define QB_ERR_COMM_OVERFLOW 69     /* Communication-buffer overflow */
#define QB_ERR_PERMISSION 70        /* Permission denied */
#define QB_ERR_DISK_NOT_READY 71    /* Disk not ready */
#define QB_ERR_DISK_MEDIA 72        /* Disk-media error */
#define QB_ERR_ADV_FEATURE 73       /* Advanced feature unavailable */
#define QB_ERR_RENAME_DISK 74       /* Rename across disks */
#define QB_ERR_PATH_ACCESS 75       /* Path/File access error */
#define QB_ERR_PATH_NOT_FOUND 76    /* Path not found */

/* Video modes */
#define QB_SCREEN_TEXT_MODE 0
#define QB_SCREEN_GRAPHICS_320x200 1
#define QB_SCREEN_GRAPHICS_640x480 2
#define QB_SCREEN_GRAPHICS_640x480_16                                                                                                                          \
    11                                    /* VGA 640x480 monochrome (2 colors)                                                                                 \
                                           */
#define QB_SCREEN_GRAPHICS_640x480_16C 12 /* VGA 640x480 16-color */
#define QB_SCREEN_GRAPHICS_320x200_256 13 /* VGA 320x200 256-color */

/* Identifier name length (dynamic, but keep for compatibility) */
#define QB_IDNAM_MAX 40

/* VGA 8x8 font data (ASCII 0-255) */
#define VGA8X8_FONT_WIDTH 8
#define VGA8X8_FONT_HEIGHT 8
extern const unsigned char vga8x8[];

/* VGA 8x14 font data (ASCII 0-255) */
#define VGA8X14_FONT_WIDTH 8
#define VGA8X14_FONT_HEIGHT 14
extern const unsigned char vga8x14[];

/* VGA 8x16 font data (ASCII 0-255) */
#define VGA8X16_FONT_WIDTH 8
#define VGA8X16_FONT_HEIGHT 16
extern const unsigned char vga8x16[];

/* VGA 16-color palette (RGB values) - defined in runtime.cc */
extern qb_byte vga_palette[16][3];
extern qb_byte vga_256_palette[256][3];

/* Sprite buffer structure */
typedef struct {
    std::string name; /* Array name */
    int x;
    int y;
    int width;
    int height;
    qb_byte *data; /* Sprite pixel data (dynamically allocated) */
    bool in_use;
} QB_SpriteBuffer;

/* Variable value union (supports all BASIC types) */
typedef union {
    qb_int64 as_int64;
    qb_double as_double;
    std::string as_string;
} QB_Value;

/* Variable structure (for hash table storage) */
typedef struct QB_Variable {
    std::string name;         /* Variable name */
    int type;                 /* Variable type (QB_TYPE_*) */
    QB_Value value;           /* Variable value */
    bool is_array;            /* True if this is an array */
    int dimensions;           /* Number of dimensions (0 if scalar) */
    int *dim_sizes;           /* Dimension sizes (dynamically allocated) */
    QB_Value *array_data;     /* Array data (dynamically allocated) */
    struct QB_Variable *next; /* Next variable in hash bucket (for collision handling) */
} QB_Variable;

/* Runtime state - uses dynamic memory allocation */
typedef struct {
    void *window; /* raylib Window is opaque/globally managed, stored for
                     reference */

    /* Video mode */
    int screen_mode;
    int width;
    int height;

    /* Text mode buffer (dynamically allocated) */
    char ***text_buffer_pages;  /* Dynamically allocated rows */
    qb_byte ***text_attr_pages; /* Dynamatically allocated color attributes */
    int text_width;
    int text_height;
    int cursor_x;
    int cursor_y;
    int active_text_page;  /* Currently active text page for writing */
    int visible_text_page; /* Currently visible text page for display */
    int num_text_pages;    /* Number of allocated text pages */
    int max_text_pages;    /* Maximum text pages (typically 4 for SCREEN 0) */

    /* Text mode colors */
    qb_byte text_foreground; /* Current foreground color (0-15, 16-31 for blinking) */
    qb_byte text_background; /* Current background color (0-15) */
    qb_byte text_border;     /* Current border color (0-15) */

    /* Graphics buffer (dynamically allocated) */
    unsigned int *graphics_buffer;

    /* Video pages for PCOPY support (dynamically allocated) */
    unsigned int **video_pages; /* Dynamically allocated array of page pointers */
    int current_video_page;     /* Currently active video page */
    int active_video_page;      /* Video page being displayed */
    int num_video_pages;        /* Number of allocated video pages */
    int max_video_pages;        /* Maximum video pages (dynamically expandable) */

    /* Last graphics position (for LINE command when first coord omitted) */
    int last_x;
    int last_y;

    /* Viewport variables */
    int viewport_width;
    int viewport_height;
    int viewport_xmin;
    int viewport_xmax;
    int viewport_ymin;
    int viewport_ymax;
    int viewport_xoff;
    int viewport_yoff;
    int viewport_xdif;
    int viewport_ydif;

    /* VIEW PRINT text viewport (for SCREEN 0 text mode) */
    int viewport_top;    /* Top row of text viewport (0-based) */
    int viewport_bottom; /* Bottom row of text viewport (0-based) */

    int graphics_cursor_x;
    int graphics_cursor_y;
    int view_screen_flag;
    int view_screen_count;
    int window_sw;
    int window_sc;

    /* Window coordinates */
    double window_xmin;
    double window_ymin;
    double window_xmax;
    double window_ymax;
    double window_xdif;
    double window_ydif;

    /* Floating-point graphics initialization variables */
    double aspect_ratio;
    double phys_to_log_xdif;
    double phys_to_log_ydif;
    double window_xdisp;
    double window_ydisp;
    double graphics_cursor_fx;
    double graphics_cursor_fy;

    /* Drawing variables */
    int line_style;
    int draw_scale;
    int draw_angle;
    int draw_fracx;

    /* Circle options */
    int circle_options;

    /* Sprite buffers (dynamically allocated) */
    QB_SpriteBuffer *sprites;
    int num_sprites;
    int max_sprites;

    /* Input state */
    int last_key;
    bool key_pressed;
    char *key_buffer; /* Dynamically allocated key buffer */
    int key_buffer_len;
    int key_buffer_capacity;

    /* Sound */
    AudioStream audio_stream;
    bool sound_enabled;

    /* Runtime flags */
    bool initialized;

    /* Command line (for COMMAND$ function) */
    char *command_line;

    /* Event handling state */
    /* KEY events (dynamically allocated for flexibility) */
    bool *key_event_enabled;
    int *key_event_handlers;
    bool *key_event_pending;
    double *key_last_press_time;
    int num_key_events;

    /* TIMER event */
    bool timer_event_enabled;
    int timer_event_handler;
    bool timer_event_pending;
    double timer_interval;
    double timer_last_trigger;

    /* PEN event */
    bool pen_event_enabled;
    int pen_event_handler;
    bool pen_event_pending;
    bool pen_down;
    int pen_last_x;
    int pen_last_y;

    /* STRIG event */
    bool strig_event_enabled;
    int strig_event_handler;
    bool *strig_event_pending;
    bool *strig_state;
    double *strig_last_press_time;
    int num_strig_events;

    /* PLAY event */
    bool play_event_enabled;
    int play_event_handler;
    bool play_event_pending;
    int play_note_count;
    int play_notes_in_queue;

    /* Variable storage (hash table for limit-removing design) */
    struct QB_Variable *variables;
    int num_variables;
    int max_variables;

    /* File descriptor management (for OPEN/CLOSE statements) */
    FILE *file_descriptors[256]; /* File numbers 1-255 (0 is unused) */
    /* Error handling */
    int last_error_code;
    int last_error_line;
} QB_RuntimeState;

/* Global runtime state */
extern QB_RuntimeState g_rt;

/* Runtime initialization and shutdown */
int QB_Initialize(void);
void QB_Shutdown(void);
void QB_ProcessEvents(void);

/* Get current screen mode */
int QB_GetScreenMode(void);

/* SCREEN statement - set video display mode */
void QB_Screen(int mode, int colorswitch, int apage, int vpage);

/* Cursor position functions */
int QB_CSRLIN(void); /* Returns current cursor row (1-based) */
int QB_POS(void);    /* Returns current cursor column (1-based) */

/* SCREEN function - Returns character or attribute at screen position */
qb_int64 QB_SCREEN(qb_int64 row, qb_int64 col, qb_int64 mode);

/* VIEW PRINT statement - Set text viewport boundaries */
void QB_ViewPrint(qb_int64 top, qb_int64 bottom);

/* Sleep/delay functions */
void QB_Sleep(double duration); /* duration in seconds */

/* Graphics functions */
qb_int64 QB_POINT(qb_int64 x, qb_int64 y); /* Returns color at pixel (x, y) */

/* File I/O functions */
int QB_Kill(const char *filename); /* Delete a file, returns 0 on success, -1 on
                                      error */

/* Directory functions */
int QB_MKDir(const char *pathname); /* Create directory, returns 0 on success,
                                       -1 on error */
int QB_RMDir(const char *pathname); /* Remove empty directory, returns 0 on
                                       success, -1 on error */
int QB_ChDir(const char *pathname); /* Change directory, returns 0 on success,
                                       -1 on error */

/* File rename function */
int QB_Name(const char *oldname, const char *newname); /* Rename file, returns 0 on success, -1 on error */

/* File number function */
int QB_FreeFile(void); /* Returns next available file number (1-255), or -1 if
                          none available */

/* File listing function */
void QB_Files(const char *pattern); /* List files matching pattern (e.g.,
                                       "*.BAS" or "*") */

/* String assignment functions */
void QB_LSET(char *dest, const char *src); /* Left-justify src in dest (modifies dest in place) */
void QB_RSET(char *dest, const char *src); /* Right-justify src in dest (modifies dest in place) */

/* Environment variable function */
std::string QB_ENVIRON(const std::string &expr); /* Get environment variable value */

/* Program termination function */
void QB_System(int code); /* Exit program with specified exit code (calls
                             QB_Shutdown then exit) */

/* CLEAR statement - clear all variables and reset state */
void QB_Clear(void); /* Clear all variables, close files, reset stack */

/* ERASE statement - clear arrays */
void QB_Erase(const std::string &array_name); /* Erase/clear an array by name
                                                 (reset to zero/empty) */

/* Array bounds functions */
int QB_LBOUND(const std::string &array_name, int dimension); /* Get lower bound of array dimension */
int QB_UBOUND(const std::string &array_name, int dimension); /* Get upper bound of array dimension */

/* MID$ statement - modify string in place */
void QB_MID_Statement(std::string &target, qb_int64 start, qb_int64 length, const std::string &replacement);

/* Get raylib window reference (for event handling) */
void *QB_GetWindow(void);

/* Command line functions */
const char *QB_GetCommandLine(void);
void QB_SetCommandLine(const char *cmdline);

/* Event handling functions */
void QB_InitEvents(void);
void QB_PollKeyEvents(void);
void QB_PollTimerEvents(void);
void QB_PollPenEvents(void);
void QB_PollStrigEvents(void);
void QB_PollPlayEvents(void);
int QB_ProcessKeyEvent(int key_num);
int QB_ProcessTimerEvent(void);
int QB_ProcessPenEvent(void);
int QB_ProcessStrigEvent(int strig_num);
int QB_ProcessPlayEvent(void);

/* Event control functions */
void QB_SetKeyEventHandler(int key_num, int line_number);
void QB_KeyEventOn(int key_num);
void QB_KeyEventOff(int key_num);
void QB_KeyEventStop(int key_num);
void QB_SetTimerEventHandler(double interval, int line_number);
void QB_TimerEventOn(void);
void QB_TimerEventOff(void);
void QB_TimerEventStop(void);
void QB_SetPenEventHandler(int line_number);
void QB_PenEventOn(void);
void QB_PenEventOff(void);
void QB_PenEventStop(void);
void QB_SetStrigEventHandler(int strig_num, int line_number);
void QB_StrigEventOn(int strig_num);
void QB_StrigEventOff(int strig_num);
void QB_StrigEventStop(int strig_num);
void QB_SetPlayEventHandler(int note_count, int line_number);
void QB_PlayEventOn(void);
void QB_PlayEventOff(void);
void QB_PlayEventStop(void);

/* BASIC statement execution functions */
/* PRINT statement */
void QB_Print(const char *text);
void QB_PrintInt(qb_int64 value);
void QB_PrintDouble(qb_double value);
void QB_PrintString(const char *str);
void QB_PrintNewline(void);
void QB_PrintTab(int columns);
void QB_PrintSpace(int spaces);
void QB_PrintUsing(const char *format, const char *value);

/* KEY statement */
void QB_Key(int action, int key_number, const char *key_string);

/* INPUT statement */
int QB_InputString(const char *prompt, std::string &value);
int QB_InputInt(const char *prompt, qb_int64 *value);
int QB_InputDouble(const char *prompt, qb_double *value);
int QB_LineInput(const char *prompt, std::string &value);
int QB_InputChar(char *ch);           /* INPUT$ function - read single character */
std::string QB_INPUT(qb_int64 count); /* INPUT$ function - read N characters */

/* Variable storage API */
int QB_SetVariableInt(const std::string &name, qb_int64 value);
int QB_SetVariableDouble(const std::string &name, qb_double value);
int QB_SetVariableString(const std::string &name, const std::string &value);
int QB_GetVariableInt(const std::string &name, qb_int64 *value);
int QB_GetVariableDouble(const std::string &name, qb_double *value);
int QB_GetVariableString(const std::string &name, std::string &value);
int QB_DeleteVariable(const std::string &name);
void QB_ClearAllVariables(void);

/* Array operations */
int QB_DefineArray(const std::string &name, int type, int dimensions, const int *dim_sizes);
int QB_SetArrayElementInt(const std::string &name, const int *indices, qb_int64 value);
int QB_SetArrayElementDouble(const std::string &name, const int *indices, qb_double value);
int QB_SetArrayElementString(const std::string &name, const int *indices, const std::string &value);
int QB_GetArrayElementInt(const std::string &name, const int *indices, qb_int64 *value);
int QB_GetArrayElementDouble(const std::string &name, const int *indices, qb_double *value);
int QB_GetArrayElementString(const std::string &name, const int *indices, std::string &value);

/* File I/O operations */
int QB_Open(int file_number, const char *filename, const char *mode);
int QB_Close(int file_number);
qb_int64 QB_LOF(int file_number);
qb_int64 QB_LOC(int file_number);
qb_int64 QB_SEEK(int file_number);
int QB_EOF(int file_number);

/* Memory management operations */
qb_int64 QB_FRE(qb_int64 value);

/* Error handling functions */
int QB_Err(void);
qb_int64 QB_Erl(void);

/* Environment variable operations */
void QB_Environ(const std::string &env_string);

/* SEEK statement */
void QB_Seek(int file_number, qb_int64 position);

/* Graphics operations - GET/PUT */
void QB_GET(qb_int64 x1, qb_int64 y1, qb_int64 x2, qb_int64 y2, const std::string &array);
void QB_PUT(qb_int64 x, qb_int64 y, const std::string &array, const std::string &operation);
void QB_PALETTE(qb_int64 attribute, qb_int64 color);

/* Error handling operations */
void QB_ON_ERROR_GOTO(const std::string &label);
void QB_ON_ERROR_RESUME_NEXT();

/* Program control operations */
void QB_Chain(const char *program_name);
void QB_Run(const char *program_name);

/* GOSUB stack operations */
void QB_GosubPush(int return_id);
int QB_GosubPop();
int QB_GosubDepth();
void QB_GosubClear();

/* Screen/Device operations */
void QB_WIDTH(qb_int64 columns, qb_int64 rows);
void QB_PCopy(qb_int64 source_page, qb_int64 dest_page);
void QB_ActivePage(qb_int64 page);
void QB_VisiblePage(qb_int64 page);

/* BASIC intrinsic functions - Math */
qb_double QB_ABS(qb_double x);
qb_double QB_SQR(qb_double x);
qb_double QB_SIN(qb_double x);
qb_double QB_COS(qb_double x);
qb_double QB_TAN(qb_double x);
qb_double QB_ATN(qb_double x);
qb_double QB_LOG(qb_double x);
qb_double QB_EXP(qb_double x);
qb_int64 QB_INT(qb_double x);
qb_int64 QB_FIX(qb_double x);
qb_int64 QB_SGN(qb_double x);
qb_double QB_RND(void);
void QB_RANDOMIZE(qb_double seed);

/* BASIC intrinsic functions - Type Conversion */
qb_int16 QB_CINT(qb_double x);
qb_int32 QB_CLNG(qb_double x);
qb_float QB_CSNG(qb_double x);
qb_double QB_CDBL(qb_double x);

/* BASIC intrinsic functions - String */
qb_int64 QB_LEN(const std::string &str);
std::string QB_LEFT(const std::string &str, qb_int64 count);
std::string QB_RIGHT(const std::string &str, qb_int64 count);
std::string QB_INKEY(void);
std::string QB_MID(const std::string &str, qb_int64 start, qb_int64 count);
#define qb_mid QB_MID /* Alias for compatibility */
qb_int64 QB_INSTR(const std::string &str, const std::string &search);
qb_int64 QB_ASC(const std::string &str);
std::string QB_CHR(qb_int64 code);
std::string QB_STR(qb_double value);
qb_double QB_VAL(const std::string &str);
std::string QB_UCASE(const std::string &str);
std::string QB_LCASE(const std::string &str);
std::string QB_SPACE(qb_int64 count);
std::string QB_STRING(qb_int64 count, qb_int64 code);
std::string QB_HEX(qb_int64 value);
std::string QB_OCT(qb_int64 value);
std::string QB_BIN(qb_int64 value);
std::string QB_LTRIM(const std::string &str);
std::string QB_RTRIM(const std::string &str);

/* BASIC intrinsic functions - Time/Date */
std::string QB_DATE(void);
std::string QB_TIME(void);
qb_double QB_TIMER(void);

/* Sound functions */
int QB_InitSound(void);
void QB_ShutdownSound(void);
void QB_Sound(int frequency, int duration, int volume); /* SOUND with optional volume */
void QB_Sound3(int frequency, int duration, int volume, int voice); /* 3-channel SOUND (Tandy/PCjr) */
void QB_Play(const char *notes);
void QB_PlayMulti(const char *notes1, const char *notes2, const char *notes3); /* PLAY multi-string (Tandy/PCjr) */
void QB_Beep(void);

/* Tandy/PCjr audio extensions */
void QB_BeepSwitch(const std::string &state);
void QB_SoundSwitch(const std::string &state);
void QB_Noise(int source, int volume, int duration);
int QB_PlayFunction(void);
void QB_PlaySwitch(const std::string &state);

/* DATA/READ support */
void QB_Error(int error_code);
void QB_RESTORE(size_t data_ptr);

/* External declarations for DATA/READ (generated by compiler) */
extern const size_t DATA_COUNT;
extern const char *const DATA_TABLE[];

/* Global data pointer for READ statement */
extern size_t B_DataPtr;

/* Graphics functions */
int QB_InitGraphics(int mode);
void QB_ShutdownGraphics(void);
void QB_ClearScreen(void);
void QB_SetPixel(int x, int y, int color);
int QB_GetPixel(int x, int y);
void QB_PSet(int x, int y, int color, int step);
void QB_PReset(int x, int y, int color, int step);
void QB_Line(int x1, int y1, int x2, int y2, int color, int fill_mode, int step1, int step2);
void QB_DrawLine(int x1, int y1, int x2, int y2, int color);
void QB_DrawBox(int x1, int y1, int x2, int y2, int color);
void QB_DrawFilledBox(int x1, int y1, int x2, int y2, int color);
void QB_DrawCircle(int x, int y, int radius, int color);
void QB_DrawCircleEx(int x, int y, int radius, int color, float start_angle, float end_angle, float aspect);
void QB_Circle(int x, int y, int radius, int color, float start_angle, float end_angle, float aspect, int step);
void QB_Paint(int x, int y, int color, int border_color);
void QB_GraphicsUpdate(void);
void QB_SetPalette(int index, int r, int g, int b);
void QB_ResetPalette(void);

/* Video page functions (for PCOPY statement) */
int QB_SetVideoPage(int page);                    /* Set active video page for drawing */
int QB_SetActivePage(int page);                   /* Set video page to display */
int QB_CopyVideoPage(int src_page, int dst_page); /* PCOPY - copy between pages */

/* Graphics initialization functions */
void QB_GraphicsInit(void);       /* Initialize graphics at runtime */
void QB_ViewportInit(void);       /* Initialize graphics viewport */
void QB_ViewportExtInit(void);    /* Initialize viewport coordinates */
void QB_GraphicsCursorInit(void); /* Calculate center of viewport */
void QB_ViewportMapCenter(void);  /* Map viewport center */
void QB_GraphicsReset(void);      /* Reset graphics variables */
void QB_GraphicsStateReset(void); /* Reset graphics state variables */

/* Floating-point graphics initialization functions */
void QB_FPGraphicsInit(void);   /* Initialize floating-point graphics */
void QB_CalcWindowCoords(void); /* Calculate window coordinate transformations */

/* Viewport functions */
void QB_SetViewport(int x1, int y1, int x2, int y2, int screen_flag, int color, int border);

/* Window functions */
void QB_WindowInit(void); /* Initialize window coordinates */
void QB_SetWindow(double x1, double y1, double x2, double y2, int screen_flag);

/* Graphics utility functions */
int QB_ProcessColorAttr(int color_attr); /* Process color attribute for graphics statements */
bool QB_InView(int x, int y);            /* Check if coordinates are within viewport boundaries */

/* Graphics position functions */
void QB_GetLastGraphicsPos(int *x, int *y);

/* PMAP functions - coordinate mapping */
double QB_PMapLogicalToPhysicalX(double logical_x);  /* PMAP(x, 0) */
double QB_PMapLogicalToPhysicalY(double logical_y);  /* PMAP(y, 1) */
double QB_PMapPhysicalToLogicalX(double physical_x); /* PMAP(x, 2) */
double QB_PMapPhysicalToLogicalY(double physical_y); /* PMAP(y, 3) */

/* Sprite functions */
void QB_ClearSprites(void);

/* Text mode functions */
void QB_InitTextMode(void);
void QB_ReallocateTextBuffer(int new_width, int new_height);
void QB_TextClear(void);
void QB_TextClearEOL(int x, int y); /* Clear to end of line */
void QB_TextPutChar(int x, int y, char ch, qb_byte attr);
char QB_TextGetChar(int x, int y);
qb_byte QB_TextGetAttr(int x, int y); /* Get color attribute at position */
void QB_TextSetCursor(int x, int y);
int QB_TextGetCursorX(void);
int QB_TextGetCursorY(void);
int QB_TextGetWidth(void); /* Get text mode line width */
void QB_TextUpdate(void);
void QB_TextSetColor(int foreground, int background, int border); /* COLOR statement for text mode */

/* QBASIC text mode statements */
void QB_Cls(int type);                                                /* CLS statement - type: 0=entire, 1=graphics, 2=text, -1=auto */
void QB_Locate(int row, int col, int c_vis, int c_start, int c_stop); /* LOCATE statement */
void QB_Color(int foreground, int background, int border);            /* COLOR statement */

/* Input functions */
int QB_InKey(void);
int QB_KeyDown(int keycode);
void QB_UpdateInput(void);

/* Audio sample rate */
#define SAMPLE_RATE 44100

/* PLAY state structure */
typedef struct {
    int octave;       /* Current octave (0-6) */
    int duration;     /* Current note duration (1-64) */
    int tempo;        /* Tempo (32-255 quarter notes per minute) */
    int volume;       /* Volume (0-15) */
    int style;        /* Style (0=foreground, 1=background) */
    int articulation; /* Articulation (0=legato, 1=normal, 2=staccato) */
    int last_note;    /* Last note played */
    bool tie_active;  /* Tie active flag */
    int voice;        /* Current voice (0-2) for Tandy/PCjr 3-voice */
} QB_PlayState;

/* Per-channel PLAY states for Tandy/PCjr 3-voice */
extern QB_PlayState play_state[3];

/* Audio buffer functions (for 3-channel mixing) */
bool channel_push(int channel, int16_t sample);
void mix_channels(void);
void channel_clear(void);

/* Tone generation with channel support */
void QB_GenerateToneChannel(int frequency, int duration_ms, int volume, int channel);

/* Rest generation with channel support */
void QB_GenerateRestChannel(int duration_ms, int channel);

/* PLAY with channel support (for 3-voice) */
void QB_PlayChannel(const char *notes, int channel);

/* Tandy/PCjr audio extensions */
void QB_BeepSwitch(const std::string &state);        /* BEEP ON/OFF - internal speaker */
void QB_SoundSwitch(const std::string &state);       /* SOUND ON/OFF - external speaker */
void QB_Noise(int source, int volume, int duration); /* NOISE statement */
int QB_PlayFunction(void);                           /* PLAY function - returns notes in buffer */
void QB_PlaySwitch(const std::string &state);        /* PLAY ON/OFF/STOP - event trapping */

/* Speaker switch states (for use by audio functions) */
extern bool beep_on;  /* Internal speaker state */
extern bool sound_on; /* External speaker state */

/* PLAY command functions */
int QB_InitializePlayState(QB_PlayState *state);
int QB_NoteToFrequency(int note, int octave);
void QB_GenerateTone(int frequency, int duration_ms, int volume);
void QB_GenerateRest(int duration_ms);
void QB_ParsePlayString(const char *play_string);

/* User-defined type functions (stub implementations) */
void QB_AllocateType(const char* type_name, size_t size);
void QB_FreeType(const char* type_name);
void* QB_GetField(void* instance, const char* field_name);
void QB_SetField(void* instance, const char* field_name, void* value, size_t size);

#endif /* QBCORE_RUNTIME_H */
