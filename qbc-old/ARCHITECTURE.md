# QBASIC Architecture Documentation

## Purpose

This document serves as historical reference for the QBASIC modernization project. It contains:

- SDL3→raylib 6 migration details and API mapping
- Compiler service design documentation
- Directory structure information

This information is preserved for understanding implementation decisions and troubleshooting. Current operational documentation is in AGENTS.md.

## Overview

This document describes the architecture of the QBASIC modernization project, which uses C++20 for all components.

## SDL3 → RAYLIB 6 Migration (COMPLETED)

### Overview

The project has been fully migrated from SDL3 to raylib 6 for the libqb runtime library. This migration provides better cross-platform support and modern graphics capabilities.

### Migration Details

#### graphics.c

- Full migration from SDL3 to raylib 6
- SDL_Renderer, SDL_Texture → Texture2D (via LoadTexture/UnloadTexture)
- SDL_UpdateTexture → UpdateTexture
- SDL_RenderClear → ClearBackground
- SDL_RenderTexture → DrawTexture
- SDL_RenderPresent → EndDrawing (within BeginDrawing/EndDrawing block)
- 32-bit pixel format: Changed from RGB24 (3 bytes per pixel) to ARGB8888 (4 bytes, unsigned int)
- QB_GraphicsUpdate: Uses UpdateTexture + BeginDrawing/ClearBackground/DrawTexture/EndDrawing
- QB_TextUpdate: Uses VGA BIOS bitmap fonts (8x8, 8x14, 8x16) with pixel-by-pixel rendering for historically accurate text rendering
- QB_Put/QB_Get: Updated sprite operations for 32-bit pixel format
- QB_CopyVideoPage: Updated memcpy size from * 3 to sizeof(unsigned int)

#### sound.c

- Full migration from SDL3 to raylib 6
- SDL_AudioStream → LoadAudioStream/UpdateAudioStream/PlayAudioStream
- SDL_PutAudioStreamData → Ring buffer → UpdateAudioStream
- SDL_CreateAudioStream → LoadAudioStream(sampleRate, sampleBits, channels)
- SDL_ResumeAudioStreamDevice → PlayAudioStream
- SDL_DestroyAudioStream → UnloadAudioStream
- SDL_ClearAudioStream → StopAudioStream + clear buffer
- SDL_AUDIO_S16 → 16-bit sample format
- Circular buffer implementation for synchronous playback

#### runtime.c

- Updated QB_Initialize/QB_Shutdown for raylib 6
- Updated QB_PollKeyEvents, QB_PollTimerEvents, QB_PollPenEvents, QB_PollStrigEvents
- Updated QB_KeyDown, QB_UpdateInput for raylib 6
- SDL_GetTicks → GetTime() (returns seconds as double, not milliseconds)
- Uint64 timing → double timing (0.1 seconds instead of 100 milliseconds)

## Component Architecture

### Component Responsibilities

**libqb (C++20 Runtime):**

- raylib 6-based graphics, text mode, sound
- Input handling (keyboard, mouse)
- Event handling (KEY, TIMER, PEN, STRIG, PLAY)
- Variable storage and array management
- File I/O
- Error handling

**compiler (C++20 Compiler):**

- Hand-rolled lexer (no generators)
- Hand-rolled recursive descent parser
- AST (expression and statement nodes)
- Code generation (C++20 output)

**qbc (Compiler Executable):**

- Main compiler application
- Links compiler
- Links libqb (for runtime library generation)
- Command-line interface

### Directory Structure

```
source/               # Source files
  libqb/              # Runtime headers and source (C++)
    raylib/           # raylib 6 static libraries
  compiler/           # Compiler headers and source (C++)

tests/                # Catch2 test suite
  catch2/             # Catch2 main
  unit/               # Unit tests (lexer, parser, codegen, runtime)
```

## Build System

### Libraries

- **libqb.a**: Single static library containing all runtime code (graphics, sound, runtime)
- **compiler**: No separate library - sources linked directly into executables

### Executables

- **qbc**: Links libqb.a + compiler sources
- **test_runner**: Links libqb.a + compiler sources

### Cross-Platform Support

- Linux (x86-64)
- macOS (aarch64)
- Windows (x86-64, MSYS/MinGW)
