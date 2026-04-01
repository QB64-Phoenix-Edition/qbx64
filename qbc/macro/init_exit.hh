//$TOKEN EXIT

    void B_LibInit(int argc, char** argv)
    {
#ifdef CMDLINE_REQUIRED
        for(int a=1; a<argc; ++a) { if(a>1) B_CmdLine += ' '; B_CmdLine += argv[a]; }
#else
        // Suppress compiler warning about unused parameters
        argc = argc;
        argv = argv;
#endif

#ifdef GFX_INIT_REQUIRED
        GFX_Init();
#endif
    }

    void B_LibDone()
    {
#ifdef GFX_INIT_REQUIRED
        GFX_Done();
#endif
    }
