    int B_ERROR_TranslateErrno(int e)
    {
        switch(e)
        {
            case EPERM:  return(70);  // permission denied
            case EACCES: return(75);  // path/file access error
            case EEXIST: return(58);  // file already exists
            case EFAULT: return(57);  // seg fault? FIXME ("Device I/O error")
            case ENAMETOOLONG:
            case EFBIG:  return(15);  // string too long
            case EISDIR: return(75);  // path/file access error
            case ELOOP:  return(16);  // too many loops (string formula too complex)
            case ENFILE:
            case EMFILE: return(78);  // too many open files
            case ENODEV: return(71);  // disk not ready? no device
            case ENXIO:  return(71);  // disk not ready? no device
            case ENOENT: return(53);  // file not found
            case ENOSPC: return(61);  // disk full
            case ENOTDIR: return(75);  // path/file access error
            case EROFS:  return(75);  // -"- (read only filesystem)
            case ETXTBSY: return(55);  // file already open
            case EIO: return(57);  // device I/O error
            case ENOMEM: return(7); // Out of memory
            case EINVAL: return(5); // illegal function call
            default:  break;
        }
        return(21); // unprintable
    }
