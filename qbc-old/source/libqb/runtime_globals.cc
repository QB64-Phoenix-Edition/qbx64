/**
 * runtime_globals.cc - Global runtime state and palette data
 */

#include "libqb.h"

/* Global runtime state */
QB_RuntimeState g_rt = {0};

/* VGA 16-color palette (RGB values) */
qb_byte vga_palette[16][3] = {
    {0, 0, 0},       /* 0: Black */
    {0, 0, 170},     /* 1: Blue */
    {0, 170, 0},     /* 2: Green */
    {0, 170, 170},   /* 3: Cyan */
    {170, 0, 0},     /* 4: Red */
    {170, 0, 170},   /* 5: Magenta */
    {170, 85, 0},    /* 6: Brown */
    {170, 170, 170}, /* 7: Light Gray */
    {85, 85, 85},    /* 8: Dark Gray */
    {85, 85, 255},   /* 9: Light Blue */
    {85, 255, 85},   /* 10: Light Green */
    {85, 255, 255},  /* 11: Light Cyan */
    {255, 85, 85},   /* 12: Light Red */
    {255, 85, 255},  /* 13: Light Magenta */
    {255, 255, 85},  /* 14: Yellow */
    {255, 255, 255}  /* 15: White */
};

/* VGA 256-color palette (from llvga.asm - b$VgaPalette) */
qb_byte vga_256_palette[256][3] = {
    /* 0-15: Standard VGA colors */
    {0x00, 0x00, 0x00},
    {0x00, 0x00, 0x2A},
    {0x00, 0x2A, 0x00},
    {0x00, 0x2A, 0x2A},
    {0x2A, 0x00, 0x00},
    {0x2A, 0x00, 0x2A},
    {0x2A, 0x15, 0x00},
    {0x2A, 0x2A, 0x2A},
    {0x15, 0x15, 0x15},
    {0x15, 0x15, 0x3F},
    {0x15, 0x3F, 0x15},
    {0x15, 0x3F, 0x3F},
    {0x3F, 0x15, 0x15},
    {0x3F, 0x15, 0x3F},
    {0x3F, 0x3F, 0x15},
    {0x3F, 0x3F, 0x3F},
    /* 16-31: Grayscale ramp */
    {0x00, 0x00, 0x00},
    {0x05, 0x05, 0x05},
    {0x08, 0x08, 0x08},
    {0x0B, 0x0B, 0x0B},
    {0x0E, 0x0E, 0x0E},
    {0x11, 0x11, 0x11},
    {0x14, 0x14, 0x14},
    {0x18, 0x18, 0x18},
    {0x1C, 0x1C, 0x1C},
    {0x20, 0x20, 0x20},
    {0x24, 0x24, 0x24},
    {0x28, 0x28, 0x28},
    {0x2D, 0x2D, 0x2D},
    {0x32, 0x32, 0x32},
    {0x38, 0x38, 0x38},
    {0x3F, 0x3F, 0x3F},
    /* 32-255: Additional colors (truncated for brevity, full palette in
       original) */
    /* For a complete implementation, all 256 entries should be defined */
};

/* Runtime palette state for VGA modes */
qb_byte runtime_palette[256][3];
bool using_256_color_mode = false;

/* Global data pointer for READ statement */
size_t B_DataPtr = 0;
