#pragma once

#include "string/qbx_string.hpp"
#include <cstdint>
#include <stack>
#include <stdexcept>

namespace QBX {
    class Error {
      public:
        enum class Code : int16_t {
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

        [[nodiscard]] static constexpr const char *GetMessage(Code code) noexcept {
            switch (code) {
            case Code::NoError:
                return "No error";
            case Code::NextWithoutFor:
                return "NEXT without FOR";
            case Code::SyntaxError:
                return "Syntax error";
            case Code::ReturnWithoutGoSub:
                return "RETURN without GOSUB";
            case Code::OutOfData:
                return "Out of DATA";
            case Code::IllegalFunctionCall:
                return "Illegal function call";
            case Code::Overflow:
                return "Overflow";
            case Code::OutOfMemory:
                return "Out of memory";
            case Code::LabelNotDefined:
                return "Label not defined";
            case Code::SubscriptOutOfRange:
                return "Subscript out of range";
            case Code::DuplicateDefinition:
                return "Duplicate definition";
            case Code::DivisionByZero:
                return "Division by zero";
            case Code::IllegalInDirectMode:
                return "Illegal in direct mode";
            case Code::TypeMismatch:
                return "Type mismatch";
            case Code::OutOfStringSpace:
                return "Out of string space";
            case Code::StringTooLong:
                return "String too long";
            case Code::StringFormulaTooComplex:
                return "String formula too complex";
            case Code::CannotContinue:
                return "Cannot continue";
            case Code::FunctionNotDefined:
                return "Function not defined";
            case Code::NoResume:
                return "No RESUME";
            case Code::ResumeWithoutError:
                return "RESUME without error";
            case Code::MissingOperand:
                return "Missing operand";
            case Code::LineBufferOverflow:
                return "Line buffer overflow";
            case Code::DeviceTimeout:
                return "Device timeout";
            case Code::DeviceFault:
                return "Device fault";
            case Code::ForWithoutNext:
                return "FOR without NEXT";
            case Code::OutOfPaper:
                return "Out of paper";
            case Code::WhileWithoutWend:
                return "WHILE without WEND";
            case Code::WendWithoutWhile:
                return "WEND without WHILE";
            case Code::DuplicateLabel:
                return "Duplicate label";
            case Code::SubprogramNotDefined:
                return "Subprogram not defined";
            case Code::ArgumentCountMismatch:
                return "Argument-count mismatch";
            case Code::ArrayNotDefined:
                return "Array not defined";
            case Code::VariableRequired:
                return "Variable required";
            case Code::FieldOverflow:
                return "FIELD overflow";
            case Code::InternalError:
                return "Internal error";
            case Code::BadFileNameOrNumber:
                return "Bad file name or number";
            case Code::FileNotFound:
                return "File not found";
            case Code::BadFileMode:
                return "Bad file mode";
            case Code::FileAlreadyOpen:
                return "File already open";
            case Code::FieldStatementActive:
                return "FIELD statement active";
            case Code::DeviceIoError:
                return "Device I/O error";
            case Code::FileAlreadyExists:
                return "File already exists";
            case Code::BadRecordLength:
                return "Bad record length";
            case Code::DiskFull:
                return "Disk full";
            case Code::InputPastEndOfFile:
                return "Input past end of file";
            case Code::BadRecordNumber:
                return "Bad record number";
            case Code::BadFileName:
                return "Bad file name";
            case Code::DirectStatementInFile:
                return "Direct statement in file";
            case Code::TooManyFiles:
                return "Too many files";
            case Code::DeviceUnavailable:
                return "Device unavailable";
            case Code::CommunicationBufferOverflow:
                return "Communication-buffer overflow";
            case Code::PermissionDenied:
                return "Permission denied";
            case Code::DiskNotReady:
                return "Disk not ready";
            case Code::DiskMediaError:
                return "Disk-media error";
            case Code::FeatureUnavailable:
                return "Feature unavailable";
            case Code::RenameAcrossDisks:
                return "Rename across disks";
            case Code::PathFileAccessError:
                return "Path/File access error";
            case Code::PathNotFound:
                return "Path not found";
            case Code::FeatureRemoved:
                return "Feature removed";
            case Code::InvalidName:
                return "Invalid name";
            case Code::TableNotFound:
                return "Table not found";
            case Code::IndexNotFound:
                return "Index not found";
            case Code::InvalidColumn:
                return "Invalid column";
            case Code::NoCurrentRecord:
                return "No current record";
            case Code::DuplicateValueForUniqueIndex:
                return "Duplicate value for unique index";
            case Code::InvalidOperationOnNullIndex:
                return "Invalid operation on NULL index";
            case Code::DatabaseNeedsRepair:
                return "Database needs repair";
            case Code::InsufficientISAMBuffers:
                return "Insufficient ISAM buffers";
            case Code::OutOfStackSpace:
                return "Out of stack space";
            case Code::InvalidHandle:
                return "Invalid handle";
            case Code::CannotFindDynamicLibraryFile:
                return "Cannot find dynamic library file";
            case Code::NoTimerAvailable:
                return "No timer available";
            case Code::FunctionNotFoundInDynamicLibrary:
                return "Function not found in dynamic library";
            case Code::GLCommandCalledOutsideOfSubGLsScope:
                return "_GL command called outside of SUB _GL's scope";
            case Code::EndSystemCalledWithinSubGLsScope:
                return "END/SYSTEM called within SUB _GL's scope";
            case Code::InvalidWhenFormsAreShowing:
                return "Invalid when forms are showing";
            case Code::MemoryRegionOutOfRange:
                return "Memory region out of range";
            case Code::InvalidSize:
                return "Invalid size";
            case Code::SourceMemoryRegionOutOfRange:
                return "Source memory region out of range";
            case Code::DestinationMemoryRegionOutOfRange:
                return "Destination memory region out of range";
            case Code::SourceAndDestinationMemoryRegionsOutOfRange:
                return "Source and destination memory regions out of range";
            case Code::SourceMemoryHasBeenFreed:
                return "Source memory has been freed";
            case Code::DestinationMemoryHasBeenFreed:
                return "Destination memory has been freed";
            case Code::MemoryAlreadyFreed:
                return "Memory already freed";
            case Code::MemoryHasBeenFreed:
                return "Memory has been freed";
            case Code::MemoryNotInitialized:
                return "Memory not initialized";
            case Code::SourceMemoryNotInitialized:
                return "Source memory not initialized";
            case Code::DestinationMemoryNotInitialized:
                return "Destination memory not initialized";
            case Code::SourceAndDestinationMemoryNotInitialized:
                return "Source and destination memory not initialized";
            case Code::SourceAndDestinationMemoryHaveBeenFreed:
                return "Source and destination memory have been freed";
            case Code::AssertFailed:
                return "_ASSERT failed";
            case Code::AssertFailedCheckConsoleForDescription:
                return "_ASSERT failed (check console for description)";
            case Code::ControlArrayElementDoesNotExist:
                return "Control array element does not exist";
            case Code::InvalidObjectArrayIndex:
                return "Invalid object array index";
            case Code::NotEnoughRoomToAllocateControlArray:
                return "Not enough room to allocate control array";
            case Code::ObjectNotAnArray:
                return "Object not an array";
            case Code::MustSpecifyIndexForObjectArray:
                return "Must specify index for object array";
            case Code::ReachedLimitCannotCreateAnyMoreControlsForThisForm:
                return "Reached limit: cannot create any more controls for this form";
            case Code::ObjectAlreadyLoaded:
                return "Object already loaded";
            case Code::CantLoadOrUnloadThisObject:
                return "Can't load or unload this object";
            case Code::CantUnloadControlsCreatedAtDesignTime:
                return "Can't unload controls created at design time";
            case Code::ObjectWasUnloaded:
                return "Object was unloaded";
            case Code::UnableToUnloadWithinThisContext:
                return "Unable to unload within this context";
            case Code::InvalidPropertyValue:
                return "Invalid property value";
            case Code::InvalidPropertyArrayIndex:
                return "Invalid property array index";
            case Code::PropertyCantBeSetAtRunTime:
                return "Property can't be set at run time";
            case Code::PropertyIsReadonly:
                return "Property is read-only";
            case Code::PropertyCantBeModifiedWhenFormIsMinimizedOrMaximized:
                return "Property can't be modified when form is minimized or maximized";
            case Code::MustSpecifyIndexWhenUsingPropertyArray:
                return "Must specify index when using property array";
            case Code::PropertyNotAvailableAtRunTime:
                return "Property not available at run time";
            case Code::PropertyCantBeSetOnThisControl:
                return "Property can't be set on this control";
            case Code::FormAlreadyDisplayedCantShowFormModally:
                return "Form already displayed; can't show form modally";
            case Code::CantShowNonModalFormWhenModalFormIsDisplayed:
                return "Can't show non-modal form when modal form is displayed";
            case Code::MustCloseOrHideTopmostModalFormFirst:
                return "Must close or hide topmost modal form first";
            case Code::MDIFormCannotBeShownModally:
                return "MDI form cannot be shown modally";
            case Code::PropertyCantBeModifiedOnMDIForm:
                return "Property can't be modified on MDI form";
            case Code::InvalidObjectReference:
                return "Invalid object reference";
            case Code::MethodNotApplicableForThisObject:
                return "Method not applicable for this object";
            case Code::PropertyNotFound:
                return "Property not found";
            case Code::PropertyOrControlNotFound:
                return "Property or control not found";
            case Code::ObjectRequired:
                return "Object required";
            case Code::InvalidObjectUse:
                return "Invalid object use";
            case Code::NoCurrentlyActiveControl:
                return "No currently active control";
            case Code::NoCurrentlyActiveForm:
                return "No currently active form";
            case Code::CantCreateAutoredrawImage:
                return "Can't create AutoRedraw image";
            default:
                return "Unprintable error";
            }
        }

        [[nodiscard]] static Error &Instance() noexcept {
            static Error instance;
            return instance;
        }

        Error(const Error &) = delete;
        Error &operator=(const Error &) = delete;
        Error(Error &&) = delete;
        Error &operator=(Error &&) = delete;

        static void SetCode(Code code = Code::IllegalFunctionCall) noexcept {
            Error &error = Instance();
            error.newError = code;
            error.occurred = code;
        }

        [[nodiscard]] static Code GetCode() noexcept {
            Error &error = Instance();
            if (error.isHandling != 0 && error.err != Code::NoError) {
                return error.err;
            }
            if (error.newError != Code::NoError) {
                return error.newError;
            }
            return error.occurred;
        }

        [[nodiscard]] static bool IsPending() noexcept {
            return Instance().newError != Code::NoError;
        }

        static void ClearPending() noexcept {
            Instance().newError = Code::NoError;
        }

        static void SetLineInfo(int32_t sourceLine, const char *includedFile, const char *mainFile) {
            Error &error = Instance();
            // If an error is already pending and its source line has already been
            // recorded (for example by $ERRORLOCATION or a previous error check),
            // do not overwrite it with the location of a later statement. This
            if ((error.newError != Code::NoError || error.isHandling > 0) && error.errorLine != 0) {
                return;
            }
            error.errorLine = sourceLine;
            error.includeErrorLine = sourceLine;
            error.includeErrorFile = (includedFile != nullptr) ? DString(includedFile) : DString("");
            error.errorFile = (mainFile != nullptr) ? DString(mainFile) : DString("");
        }

        [[nodiscard]] static int32_t GetErrorLine() noexcept {
            return Instance().errorLine;
        }

        [[nodiscard]] static int32_t GetIncludedErrorLine() noexcept {
            return Instance().includeErrorLine;
        }

        [[nodiscard]] static DString GetErrorFile() {
            return Instance().errorFile;
        }

        [[nodiscard]] static DString GetIncludedErrorFile() {
            return Instance().includeErrorFile;
        }

        [[nodiscard]] static DString GetMessage() {
            return {GetMessage(GetCode())};
        }

        [[nodiscard]] static int32_t GetErr() noexcept {
            return static_cast<int32_t>(Instance().err);
        }

        static void SetErr(Code code) noexcept {
            Instance().err = code;
        }

        static void SetHandling(bool handling) noexcept {
            Error &error = Instance();
            error.isHandling = handling ? 1 : 0;
            if (!error.isHandling) {
                error.errorLine = 0;
                error.includeErrorLine = 0;
                error.errorFile = DString("");
                error.includeErrorFile = DString("");
            }
        }

        [[nodiscard]] static bool IsHandling() noexcept {
            return Instance().isHandling != 0;
        }

        [[nodiscard]] static int64_t GetGotoLine() noexcept {
            return Instance().gotoLine;
        }

        static void SetGotoLine(int64_t line) noexcept {
            Instance().gotoLine = line;
        }

        static int32_t ConsumePending() noexcept {
            Error &error = Instance();
            auto code = static_cast<int32_t>(error.newError);
            error.newError = Code::NoError;
            return code;
        }

        static void SetPending(Code code) noexcept {
            Instance().newError = code;
        }

        static void PushHandlerHistory(int64_t handlerId) {
            Instance().handlerHistory.push(handlerId);
        }

        [[nodiscard]] static bool HasHandlerHistory() noexcept {
            return !Instance().handlerHistory.empty();
        }

        [[nodiscard]] static int64_t PeekHandlerHistory() noexcept {
            if (Instance().handlerHistory.empty()) {
                return 0;
            }
            return Instance().handlerHistory.top();
        }

        static bool PopHandlerHistory(int64_t &handlerId) noexcept {
            if (Instance().handlerHistory.empty()) {
                return false;
            }
            handlerId = Instance().handlerHistory.top();
            Instance().handlerHistory.pop();
            return true;
        }

        static void ClearHandlerHistory() noexcept {
            while (!Instance().handlerHistory.empty()) {
                Instance().handlerHistory.pop();
            }
        }

        static void Reset() noexcept {
            auto &inst = Instance();
            inst.newError = Code::NoError;
            inst.occurred = Code::NoError;
            inst.gotoLine = 0;
            inst.isHandling = 0;
            inst.err = Code::NoError;
            inst.retry = 0;
            inst.errorLine = 0;
            inst.includeErrorLine = 0;
            inst.errorFile = {};
            inst.includeErrorFile = {};
            while (!inst.handlerHistory.empty()) {
                inst.handlerHistory.pop();
            }
        }

        // BASIC-language builtins.
        static void Raise(Code code = Code::IllegalFunctionCall) noexcept {
            SetCode(code);
        }

        // _ASSERT runtime support. If condition is false, sets line info, optionally
        // prints a message to the console, and raises the appropriate assert error.
        static void Assert(bool condition, const DString &message, bool console, int32_t sourceLine, const char *includedFile, const char *mainFile);

        [[nodiscard]] static int32_t Number() noexcept {
            return static_cast<int32_t>(GetCode());
        }

        [[nodiscard]] static int32_t Line() noexcept {
            return GetErrorLine();
        }

        [[nodiscard]] static DString File() {
            return GetErrorFile();
        }

        [[nodiscard]] static int32_t IncludedLine() noexcept {
            return GetIncludedErrorLine();
        }

        [[nodiscard]] static DString IncludedFile() {
            return GetIncludedErrorFile();
        }

        [[nodiscard]] static DString Message() noexcept(noexcept(GetMessage())) {
            return GetMessage();
        }

        [[nodiscard]] static DString Message(Code code) {
            return {GetMessage(code)};
        }

        [[noreturn]] static void AbortUnhandled();

      private:
        /// @brief Private constructor (use Instance() to access).
        Error() noexcept = default;

        Code newError{Code::NoError};
        Code occurred{Code::NoError};
        int64_t gotoLine{0};
        int32_t isHandling{0};
        Code err{Code::NoError};
        [[maybe_unused]] int32_t retry{0};
        int32_t errorLine{0};
        int32_t includeErrorLine{0};
        DString errorFile;
        DString includeErrorFile;
        std::stack<int64_t> handlerHistory;
    };

    struct ResumeException : public std::exception {
        int64_t labelId;

        explicit ResumeException(int64_t id) : labelId(id) {}
    };

    /// @brief RAII guard used by ON LOCAL ERROR codegen.
    /// Saves the active error handler ID on construction; restores it on destruction (procedure exit).
    /// This implements the PDS 7.1 "local error handler" scoping rule: the handler is automatically
    /// disabled when the procedure that installed it returns.
    struct LocalErrorScope final {
        int64_t savedHandler;

        LocalErrorScope() noexcept : savedHandler(Error::GetGotoLine()) {}

        explicit LocalErrorScope(int64_t h) noexcept : savedHandler(h) {}

        ~LocalErrorScope() noexcept {
            Error::SetGotoLine(savedHandler);
        }

        // Non-copyable, non-movable — tied to the stack frame.
        LocalErrorScope(const LocalErrorScope &) = delete;
        LocalErrorScope &operator=(const LocalErrorScope &) = delete;
        LocalErrorScope(LocalErrorScope &&) = delete;
        LocalErrorScope &operator=(LocalErrorScope &&) = delete;
    };

    // Indirect goto is emitted directly into the generated C++ function body
    // so the target label belongs to the same stack frame.  This is the
    // portable replacement for the previous x86-only inline assembly jump.
} // namespace QBX
