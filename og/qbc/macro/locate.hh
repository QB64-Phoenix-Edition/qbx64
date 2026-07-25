#include "macro/screen.hh"

    void B_StmtLOCATE(int row, int col=-1)
    {
        if(row != -1 || col != -1)
        {
            std::pair<int,int> pos;
            if(row == -1 || col == -1) pos = CurScreen->GetCursorPos();
            if(col != -1) pos.first = col;
            if(row != -1) pos.second = row;
            CurScreen->SetCursorPos(pos);
        }
    }
