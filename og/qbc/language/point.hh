//$TOKEN        POINT
//$NUM_FUNCTION (N,N)

    int B_FuncPOINT(double x,double y)
    {
        std::pair<int,int> coord = CurScreen->TranslateCoord(false,x,y);
        return CurScreen->GetPixel(coord.first,coord.second);
    }

//$TOKEN        POINT
//$NUM_FUNCTION (N)

    int B_FuncPOINT(int whattoreport)
    {
        switch(whattoreport)
        {
            case 0: // physical x coordinate
            case 1: // physical y coordinate
            case 2: // current view x coordinate
            case 3: // current view y coordinate
                // TODO
                return 0;
            default: B_ERROR(5); // Illegal function call
        }
    }
