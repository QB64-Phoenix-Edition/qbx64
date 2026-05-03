#pragma once

#include "qbx_string.hpp"
#include <cstdint>
#include <stack>

namespace QBC {
    enum class ErrorCode : uint16_t {
        NoError = 0,
        NextWithoutFor = 1,
        SyntaxError = 2,
        ReturnWithoutGoSub = 3,
        OutOfData = 4,
        IllegalFunctionCall = 5,
        Overflow = 6,
        OutOfMemory = 7,
        LabelNotDefined = 8,
        SubscriptOutOfRange = 9,
        DuplicateDefinition = 10,
        DivisionByZero = 11,
        IllegalInDirectMode = 12,
        TypeMismatch = 13,
        OutOfStringSpace = 14,
        StringTooLong = 15,
        StringFormulaTooComplex = 16,
        CannotContinue = 17,
        FunctionNotDefined = 18,
        NoResume = 19,
        ResumeWithoutError = 20,
        MissingOperand = 22,
        LineBufferOverflow = 23,
        DeviceTimeout = 24,
        DeviceFault = 25,
        ForWithoutNext = 26,
        OutOfPaper = 27,
        WhileWithoutWend = 29,
        WendWithoutWhile = 30,
        DuplicateLabel = 33,
        SubprogramNotDefined = 35,
        ArgumentCountMismatch = 37,
        ArrayNotDefined = 38,
        VariableRequired = 40,
        FieldOverflow = 50,
        InternalError = 51,
        BadFileNameOrNumber = 52,
        FileNotFound = 53,
        BadFileMode = 54,
        FileAlreadyOpen = 55,
        FieldStatementActive = 56,
        DeviceIoError = 57,
        FileAlreadyExists = 58,
        BadRecordLength = 59,
        DiskFull = 61,
        InputPastEndOfFile = 62,
        BadRecordNumber = 63,
        BadFileName = 64,
        DirectStatementInFile = 66,
        TooManyFiles = 67,
        DeviceUnavailable = 68,
        CommunicationBufferOverflow = 69,
        PermissionDenied = 70,
        DiskNotReady = 71,
        DiskMediaError = 72,
        FeatureUnavailable = 73,
        RenameAcrossDisks = 74,
        PathFileAccessError = 75,
        PathNotFound = 76,
        FeatureRemoved = 80,
        InvalidName = 81,
        TableNotFound = 82,
        IndexNotFound = 83,
        InvalidColumn = 84,
        NoCurrentRecord = 85,
        DuplicateValueForUniqueIndex = 86,
        InvalidOperationOnNullIndex = 87,
        DatabaseNeedsRepair = 88,
        InsufficientISAMBuffers = 89,
        OutOfStackSpace = 256,
        InvalidHandle = 258,
        CannotFindDynamicLibraryFile = 259,
        NoTimerAvailable = 260,
        FunctionNotFoundInDynamicLibrary = 261,
        GLCommandCalledOutsideOfSubGLsScope = 270,
        EndSystemCalledWithinSubGLsScope = 271,
        InvalidWhenFormsAreShowing = 272,
        MemoryRegionOutOfRange = 300,
        InvalidSize = 301,
        SourceMemoryRegionOutOfRange = 302,
        DestinationMemoryRegionOutOfRange = 303,
        SourceAndDestinationMemoryRegionsOutOfRange = 304,
        SourceMemoryHasBeenFreed = 305,
        DestinationMemoryHasBeenFreed = 306,
        MemoryAlreadyFreed = 307,
        MemoryHasBeenFreed = 308,
        MemoryNotInitialized = 309,
        SourceMemoryNotInitialized = 310,
        DestinationMemoryNotInitialized = 311,
        SourceAndDestinationMemoryNotInitialized = 312,
        SourceAndDestinationMemoryHaveBeenFreed = 313,
        AssertFailed = 314,
        AssertFailedCheckConsoleForDescription = 315,
        ControlArrayElementDoesNotExist = 340,
        InvalidObjectArrayIndex = 341,
        NotEnoughRoomToAllocateControlArray = 342,
        ObjectNotAnArray = 343,
        MustSpecifyIndexForObjectArray = 344,
        ReachedLimitCannotCreateAnyMoreControlsForThisForm = 345,
        ObjectAlreadyLoaded = 360,
        CantLoadOrUnloadThisObject = 361,
        CantUnloadControlsCreatedAtDesignTime = 362,
        ObjectWasUnloaded = 364,
        UnableToUnloadWithinThisContext = 365,
        InvalidPropertyValue = 380,
        InvalidPropertyArrayIndex = 381,
        PropertyCantBeSetAtRunTime = 382,
        PropertyIsReadonly = 383,
        PropertyCantBeModifiedWhenFormIsMinimizedOrMaximized = 384,
        MustSpecifyIndexWhenUsingPropertyArray = 385,
        PropertyNotAvailableAtRunTime = 386,
        PropertyCantBeSetOnThisControl = 387,
        FormAlreadyDisplayedCantShowFormModally = 400,
        CantShowNonModalFormWhenModalFormIsDisplayed = 401,
        MustCloseOrHideTopmostModalFormFirst = 402,
        MDIFormCannotBeShownModally = 403,
        PropertyCantBeModifiedOnMDIForm = 410,
        InvalidObjectReference = 420,
        MethodNotApplicableForThisObject = 421,
        PropertyNotFound = 422,
        PropertyOrControlNotFound = 423,
        ObjectRequired = 424,
        InvalidObjectUse = 425,
        NoCurrentlyActiveControl = 430,
        NoCurrentlyActiveForm = 431,
        CantCreateAutoredrawImage = 480
    };

    constexpr const char *GetErrorMessage(ErrorCode code) noexcept {
        switch (code) {
        case ErrorCode::NoError:
            return "No error";
        case ErrorCode::NextWithoutFor:
            return "NEXT without FOR";
        case ErrorCode::SyntaxError:
            return "Syntax error";
        case ErrorCode::ReturnWithoutGoSub:
            return "RETURN without GOSUB";
        case ErrorCode::OutOfData:
            return "Out of DATA";
        case ErrorCode::IllegalFunctionCall:
            return "Illegal function call";
        case ErrorCode::Overflow:
            return "Overflow";
        case ErrorCode::OutOfMemory:
            return "Out of memory";
        case ErrorCode::LabelNotDefined:
            return "Label not defined";
        case ErrorCode::SubscriptOutOfRange:
            return "Subscript out of range";
        case ErrorCode::DuplicateDefinition:
            return "Duplicate definition";
        case ErrorCode::DivisionByZero:
            return "Division by zero";
        case ErrorCode::IllegalInDirectMode:
            return "Illegal in direct mode";
        case ErrorCode::TypeMismatch:
            return "Type mismatch";
        case ErrorCode::OutOfStringSpace:
            return "Out of string space";
        case ErrorCode::StringTooLong:
            return "String too long";
        case ErrorCode::StringFormulaTooComplex:
            return "String formula too complex";
        case ErrorCode::CannotContinue:
            return "Cannot continue";
        case ErrorCode::FunctionNotDefined:
            return "Function not defined";
        case ErrorCode::NoResume:
            return "No RESUME";
        case ErrorCode::ResumeWithoutError:
            return "RESUME without error";
        case ErrorCode::MissingOperand:
            return "Missing operand";
        case ErrorCode::LineBufferOverflow:
            return "Line buffer overflow";
        case ErrorCode::DeviceTimeout:
            return "Device timeout";
        case ErrorCode::DeviceFault:
            return "Device fault";
        case ErrorCode::ForWithoutNext:
            return "FOR without NEXT";
        case ErrorCode::OutOfPaper:
            return "Out of paper";
        case ErrorCode::WhileWithoutWend:
            return "WHILE without WEND";
        case ErrorCode::WendWithoutWhile:
            return "WEND without WHILE";
        case ErrorCode::DuplicateLabel:
            return "Duplicate label";
        case ErrorCode::SubprogramNotDefined:
            return "Subprogram not defined";
        case ErrorCode::ArgumentCountMismatch:
            return "Argument-count mismatch";
        case ErrorCode::ArrayNotDefined:
            return "Array not defined";
        case ErrorCode::VariableRequired:
            return "Variable required";
        case ErrorCode::FieldOverflow:
            return "FIELD overflow";
        case ErrorCode::InternalError:
            return "Internal error";
        case ErrorCode::BadFileNameOrNumber:
            return "Bad file name or number";
        case ErrorCode::FileNotFound:
            return "File not found";
        case ErrorCode::BadFileMode:
            return "Bad file mode";
        case ErrorCode::FileAlreadyOpen:
            return "File already open";
        case ErrorCode::FieldStatementActive:
            return "FIELD statement active";
        case ErrorCode::DeviceIoError:
            return "Device I/O error";
        case ErrorCode::FileAlreadyExists:
            return "File already exists";
        case ErrorCode::BadRecordLength:
            return "Bad record length";
        case ErrorCode::DiskFull:
            return "Disk full";
        case ErrorCode::InputPastEndOfFile:
            return "Input past end of file";
        case ErrorCode::BadRecordNumber:
            return "Bad record number";
        case ErrorCode::BadFileName:
            return "Bad file name";
        case ErrorCode::DirectStatementInFile:
            return "Direct statement in file";
        case ErrorCode::TooManyFiles:
            return "Too many files";
        case ErrorCode::DeviceUnavailable:
            return "Device unavailable";
        case ErrorCode::CommunicationBufferOverflow:
            return "Communication-buffer overflow";
        case ErrorCode::PermissionDenied:
            return "Permission denied";
        case ErrorCode::DiskNotReady:
            return "Disk not ready";
        case ErrorCode::DiskMediaError:
            return "Disk-media error";
        case ErrorCode::FeatureUnavailable:
            return "Feature unavailable";
        case ErrorCode::RenameAcrossDisks:
            return "Rename across disks";
        case ErrorCode::PathFileAccessError:
            return "Path/File access error";
        case ErrorCode::PathNotFound:
            return "Path not found";
        case ErrorCode::FeatureRemoved:
            return "Feature removed";
        case ErrorCode::InvalidName:
            return "Invalid name";
        case ErrorCode::TableNotFound:
            return "Table not found";
        case ErrorCode::IndexNotFound:
            return "Index not found";
        case ErrorCode::InvalidColumn:
            return "Invalid column";
        case ErrorCode::NoCurrentRecord:
            return "No current record";
        case ErrorCode::DuplicateValueForUniqueIndex:
            return "Duplicate value for unique index";
        case ErrorCode::InvalidOperationOnNullIndex:
            return "Invalid operation on NULL index";
        case ErrorCode::DatabaseNeedsRepair:
            return "Database needs repair";
        case ErrorCode::InsufficientISAMBuffers:
            return "Insufficient ISAM buffers";
        case ErrorCode::OutOfStackSpace:
            return "Out of stack space";
        case ErrorCode::InvalidHandle:
            return "Invalid handle";
        case ErrorCode::CannotFindDynamicLibraryFile:
            return "Cannot find dynamic library file";
        case ErrorCode::NoTimerAvailable:
            return "No timer available";
        case ErrorCode::FunctionNotFoundInDynamicLibrary:
            return "Function not found in dynamic library";
        case ErrorCode::GLCommandCalledOutsideOfSubGLsScope:
            return "_GL command called outside of SUB _GL's scope";
        case ErrorCode::EndSystemCalledWithinSubGLsScope:
            return "END/SYSTEM called within SUB _GL's scope";
        case ErrorCode::InvalidWhenFormsAreShowing:
            return "Invalid when forms are showing";
        case ErrorCode::MemoryRegionOutOfRange:
            return "Memory region out of range";
        case ErrorCode::InvalidSize:
            return "Invalid size";
        case ErrorCode::SourceMemoryRegionOutOfRange:
            return "Source memory region out of range";
        case ErrorCode::DestinationMemoryRegionOutOfRange:
            return "Destination memory region out of range";
        case ErrorCode::SourceAndDestinationMemoryRegionsOutOfRange:
            return "Source and destination memory regions out of range";
        case ErrorCode::SourceMemoryHasBeenFreed:
            return "Source memory has been freed";
        case ErrorCode::DestinationMemoryHasBeenFreed:
            return "Destination memory has been freed";
        case ErrorCode::MemoryAlreadyFreed:
            return "Memory already freed";
        case ErrorCode::MemoryHasBeenFreed:
            return "Memory has been freed";
        case ErrorCode::MemoryNotInitialized:
            return "Memory not initialized";
        case ErrorCode::SourceMemoryNotInitialized:
            return "Source memory not initialized";
        case ErrorCode::DestinationMemoryNotInitialized:
            return "Destination memory not initialized";
        case ErrorCode::SourceAndDestinationMemoryNotInitialized:
            return "Source and destination memory not initialized";
        case ErrorCode::SourceAndDestinationMemoryHaveBeenFreed:
            return "Source and destination memory have been freed";
        case ErrorCode::AssertFailed:
            return "_ASSERT failed";
        case ErrorCode::AssertFailedCheckConsoleForDescription:
            return "_ASSERT failed (check console for description)";
        case ErrorCode::ControlArrayElementDoesNotExist:
            return "Control array element does not exist";
        case ErrorCode::InvalidObjectArrayIndex:
            return "Invalid object array index";
        case ErrorCode::NotEnoughRoomToAllocateControlArray:
            return "Not enough room to allocate control array";
        case ErrorCode::ObjectNotAnArray:
            return "Object not an array";
        case ErrorCode::MustSpecifyIndexForObjectArray:
            return "Must specify index for object array";
        case ErrorCode::ReachedLimitCannotCreateAnyMoreControlsForThisForm:
            return "Reached limit: cannot create any more controls for this form";
        case ErrorCode::ObjectAlreadyLoaded:
            return "Object already loaded";
        case ErrorCode::CantLoadOrUnloadThisObject:
            return "Can't load or unload this object";
        case ErrorCode::CantUnloadControlsCreatedAtDesignTime:
            return "Can't unload controls created at design time";
        case ErrorCode::ObjectWasUnloaded:
            return "Object was unloaded";
        case ErrorCode::UnableToUnloadWithinThisContext:
            return "Unable to unload within this context";
        case ErrorCode::InvalidPropertyValue:
            return "Invalid property value";
        case ErrorCode::InvalidPropertyArrayIndex:
            return "Invalid property array index";
        case ErrorCode::PropertyCantBeSetAtRunTime:
            return "Property can't be set at run time";
        case ErrorCode::PropertyIsReadonly:
            return "Property is read-only";
        case ErrorCode::PropertyCantBeModifiedWhenFormIsMinimizedOrMaximized:
            return "Property can't be modified when form is minimized or maximized";
        case ErrorCode::MustSpecifyIndexWhenUsingPropertyArray:
            return "Must specify index when using property array";
        case ErrorCode::PropertyNotAvailableAtRunTime:
            return "Property not available at run time";
        case ErrorCode::PropertyCantBeSetOnThisControl:
            return "Property can't be set on this control";
        case ErrorCode::FormAlreadyDisplayedCantShowFormModally:
            return "Form already displayed; can't show form modally";
        case ErrorCode::CantShowNonModalFormWhenModalFormIsDisplayed:
            return "Can't show non-modal form when modal form is displayed";
        case ErrorCode::MustCloseOrHideTopmostModalFormFirst:
            return "Must close or hide topmost modal form first";
        case ErrorCode::MDIFormCannotBeShownModally:
            return "MDI form cannot be shown modally";
        case ErrorCode::PropertyCantBeModifiedOnMDIForm:
            return "Property can't be modified on MDI form";
        case ErrorCode::InvalidObjectReference:
            return "Invalid object reference";
        case ErrorCode::MethodNotApplicableForThisObject:
            return "Method not applicable for this object";
        case ErrorCode::PropertyNotFound:
            return "Property not found";
        case ErrorCode::PropertyOrControlNotFound:
            return "Property or control not found";
        case ErrorCode::ObjectRequired:
            return "Object required";
        case ErrorCode::InvalidObjectUse:
            return "Invalid object use";
        case ErrorCode::NoCurrentlyActiveControl:
            return "No currently active control";
        case ErrorCode::NoCurrentlyActiveForm:
            return "No currently active form";
        case ErrorCode::CantCreateAutoredrawImage:
            return "Can't create AutoRedraw image";
        default:
            return "Unprintable error";
        }
    }

    // ---------------------------------------------------------------------------
    // Error state globals (defined in qbx_error.cpp)
    // ---------------------------------------------------------------------------

    extern int32_t var_int32_new_error;
    extern int32_t var_int32_error_occurred;
    extern int32_t var_int32_error_goto_line;
    extern int32_t var_int32_error_handling;
    extern int32_t var_int32_error_err;
    extern int32_t var_int32_error_retry;
    extern int32_t var_int32_error_line;
    extern int32_t var_int32_error_incl_line;
    extern String var_string_error_file;
    extern String var_string_error_incl_file;
    extern std::stack<int32_t> var_stack_error_handler_history;

// Short alias for generated code compatibility
#define new_error var_int32_new_error

    // ---------------------------------------------------------------------------
    // Error runtime — inline implementations
    // ---------------------------------------------------------------------------

    inline int32_t CurrentErrorCode() noexcept {
        if (var_int32_error_handling != 0 && var_int32_error_err != 0) {
            return var_int32_error_err;
        }
        if (var_int32_new_error != 0) {
            return var_int32_new_error;
        }
        return var_int32_error_occurred;
    }

    inline String ErrorMessageFromCode(int32_t code) {
        if (code < 0) {
            code = -code;
        }
        return String(GetErrorMessage(static_cast<ErrorCode>(static_cast<uint16_t>(code))));
    }

    inline void error(int32_t code) {
        if (code == 0) {
            code = 5;
        }
        var_int32_new_error = code;
        var_int32_error_occurred = code;
    }

    inline bool is_error_pending() noexcept {
        return var_int32_new_error != 0;
    }

    inline void set_error_context(int32_t sourceLine, const char *includedSourceFile, const char *mainSourceFile) {
        var_int32_error_line = sourceLine;
        var_int32_error_incl_line = sourceLine;
        var_string_error_incl_file = includedSourceFile ? String(includedSourceFile) : String("");
        var_string_error_file = mainSourceFile ? String(mainSourceFile) : String("");
    }

    [[noreturn]] void abort_unhandled_error();

    inline int32_t func_err() noexcept {
        return CurrentErrorCode();
    }

    inline int32_t func_erl() noexcept {
        return var_int32_error_line;
    }

    inline int32_t func__errorline() noexcept {
        return var_int32_error_line;
    }

    inline int32_t func__inclerrorline() noexcept {
        return var_int32_error_incl_line;
    }

    inline String func__inclerrorfile() {
        return var_string_error_incl_file;
    }

    inline String func__errorfile() {
        return var_string_error_file;
    }

    inline String func__errormessage() {
        return ErrorMessageFromCode(CurrentErrorCode());
    }

    inline String func__errormessage(int32_t code) {
        if (code == 0) {
            return ErrorMessageFromCode(CurrentErrorCode());
        }
        return ErrorMessageFromCode(code);
    }

    inline String func__error() {
        return func__errormessage();
    }

    inline String func__error(int32_t code) {
        return func__errormessage(code);
    }

    // RAII guard used by ON _LOCAL ERROR codegen.
    // Saves the active error handler ID on construction; restores it on destruction (procedure exit).
    // This implements the PDS 7.1 "local error handler" scoping rule: the handler is automatically
    // disabled when the procedure that installed it returns.
    struct LocalErrorScope final {
        int32_t savedHandler;

        explicit LocalErrorScope(int32_t h) noexcept : savedHandler(h) {}

        ~LocalErrorScope() noexcept {
            var_int32_error_goto_line = savedHandler;
        }

        // Non-copyable, non-movable — tied to the stack frame.
        LocalErrorScope(const LocalErrorScope &) = delete;
        LocalErrorScope &operator=(const LocalErrorScope &) = delete;
        LocalErrorScope(LocalErrorScope &&) = delete;
        LocalErrorScope &operator=(LocalErrorScope &&) = delete;
    };

} // namespace QBC
