//$TOKEN        DRAW
//$STATEMENT    S

#include <cctype>
#include <cmath>
#include "macro/varptr_readnum.hh"
#include "macro/varptr_readstr.hh"
#include "macro/screen.hh"
#include "macro/screen_line.hh"

    struct DrawInfo
    {
        int Recursion = 0;
        int Tangle = 0;
        int Color = 0;
        int Scale = 0;
        bool DontDraw = false;
        bool MoveAndReturn = false;
        float msina = 0.f, cosa = 0.f, dsina = 0.f;
    };

    int DrawGetInt(const std::string& commands, std::size_t& a, int& sign)
    {
        sign=0;
        const auto b = commands.size();
        while(a < b)
            switch(commands[a])
            {
                case ' ': case '\t': ++a; continue;
                case '-': if(sign) B_ERROR(5); sign = -1; ++a; break;
                case '+': if(sign) B_ERROR(5); sign = +1; ++a; break;
                case '=':
                {
                    ++a;
                    if(a + VARPTR_LENGTH > commands.size()) B_ERROR(5);
                    int n = (int)VARPTR_ReadNum(commands.c_str() + a);
                    a += VARPTR_LENGTH;
                    return n;
                }
                case '0' ... '9':
                {
                    int result = 0;
                    while(a < b && commands[a] >= '0' && commands[a] <= '9')
                        result = result*10 + (commands[a++] - '0');
                    return result;
                }
                default: B_ERROR(5);
            }
        B_ERROR(5);
        return 0;
    }

    void DoDraw(DrawInfo& info, const std::string& commands)
    {
        if(++info.Recursion > 50)
        {
            B_ERROR(79); // stack overflow
        }

        int movex=0, movey=0;
        char cmd=0;

        const auto b = commands.size();
        for(std::size_t a=0; a<b; )
            switch(cmd = std::toupper(commands[a++]))
            {
                case ' ': case '\t': continue;
                case 'B': info.DontDraw      = true; break;
                case 'N': info.MoveAndReturn = true; break;
                case 'H': movex=-1;movey=-1; goto Move;
                case 'U': movex=0; movey=-1; goto Move;
                case 'E': movex=1; movey=-1; goto Move;
                case 'L': movex=-1;movey=0; goto Move;
                case 'R': movex=-1;movey=0; goto Move;
                case 'G': movex=-1;movey=1; goto Move;
                case 'D': movex=0; movey=1; goto Move;
                case 'F': movex=1; movey=1; goto Move;
                { Move:
                    int sign = 0, amount = DrawGetInt(commands, a, sign) * info.Scale;
                    if(sign != 0) B_ERROR(5);
                    // sign is 0. We can ignore it from now on.
                    movex *= amount;
                    movey *= amount;

                    float mx = movex, my = movey;
                    if(info.Tangle != 0 && info.Tangle != 360 && info.Tangle != -360)
                    {
                        mx = movex * info.msina + movey * info.cosa;
                        my = movex * info.cosa  + movey * info.dsina;
                    }

                    int endx = (int)(GFXcursor.first  + mx);
                    int endy = (int)(GFXcursor.second + my);

                    if(!info.DontDraw)
                    {
                        Line(GFXcursor.first, GFXcursor.second, endx, endy, info.Color); // FIXME
                    }
                    if(!info.MoveAndReturn)
                    {
                        GFXcursor.first  = endx;
                        GFXcursor.second = endy;
                    }
                    info.DontDraw = info.MoveAndReturn = false;
                    break;
                }
                case 'M':
                {
                    int signx = 0, signy = 0;
                    movex = DrawGetInt(commands, a, signx); if(signx < 0) movex = -movex;
                    movey = DrawGetInt(commands, a, signy); if(signy < 0) movey = -movey;
                    float mx = movex, my = movey;
                    if(info.Tangle != 0 && info.Tangle != 360 && info.Tangle != -360)
                    {
                        mx = movex * info.msina + movey * info.cosa;
                        my = movex * info.cosa  + movey * info.dsina;
                    }
                    if(signx) mx += GFXcursor.first;  else if(GFXviewSet && !VIEWscreen) mx += GFXview.first.first;
                    if(signy) my += GFXcursor.second; else if(GFXviewSet && !VIEWscreen) my += GFXview.first.second;

                    int endx = (int)(mx);
                    int endy = (int)(my);

                    Line(GFXcursor.first, GFXcursor.second, endx, endy, info.Color); // FIXME
                    GFXcursor.first  = endx;
                    GFXcursor.second = endy;
                    info.DontDraw = info.MoveAndReturn = false;
                    break;
                }
                case 'T':
                    if(a >= b || std::toupper(commands[a]) != 'A') goto errcase;
                    ++a; // fallthru
                case 'A':
                {
                    int sign = 0, angle = DrawGetInt(commands, a, sign);
                    if(sign > 1) B_ERROR(5);
                    if(sign < 0) angle = -angle;
                    if(cmd == 'A') angle *= 90;
                    if(angle < -360 || angle > 360) B_ERROR(5);
                    info.Tangle = angle;

                    if(info.Tangle != 0 && info.Tangle != 360 && info.Tangle != -360)
                    {
                        const float rad    = angle * float(3.141592653589793 / 360.0);
                        const float aspect = GetAspect();
                        info.cosa  = std::cos(rad);
                        info.msina = -std::sin(rad) * aspect;
                        info.dsina =  std::sin(rad) / aspect;
                    }
                    break;
                }
                case 'C':
                {
                    int sign = 0, color = DrawGetInt(commands, a, sign);
                    if(sign != 0) B_ERROR(5);
                    info.Color = color;
                    break;
                }
                case 'S':
                {
                    int sign = 0, scale = DrawGetInt(commands, a, sign);
                    if(sign != 0 || scale < 1 || scale > 255) B_ERROR(5);
                    info.Scale = scale;
                    break;
                }
                case 'P':
                {
                    int sign1 = 0, color1 = DrawGetInt(commands, a, sign1);
                    int sign2 = 0, color2 = DrawGetInt(commands, a, sign2);
                    if(sign1 || sign2 || color1 < 0 || color2 < 0) B_ERROR(5);
                    Paint(color1, color2); // FIXME
                    break;
                }
                case 'X':
                {
                    if(a + VARPTR_LENGTH > commands.size()) B_ERROR(5);
                    const std::string& subcommand = VARPTR_ReadStr(commands.c_str()+a);
                    a += VARPTR_LENGTH;
                    DoDraw(info, subcommand);
                    break;
                }
                default:
                errcase:
                    B_ERROR(5);
            }
        --info.Recursion;
    }

    void B_StmtDRAW(const std::string& commands)
    {
        /* Cursor movement:
            Optional prefix:
             B = move, but do not draw
             N = move, and return to original position when done
            Commands:
               HUE
               L R [n] = each of these moves by [n] to the indicated
               GDF       direction

               M x,y   = move absolute or relative
                           +x = move right by x
                           -x = move left by x
                           x = move to absolute x coordinate
                         same for y
          Angle, color and rotation:
             A n = set angle of rotation to n*90 degrees.
                   Note: Figures rotated by 90 or 270 degrees are scaled so
                         that they appear the same size on 4/3 monitor.
             TA n = turn an angle of degrees (-360 to 360)

             C n = set color to n
             S n = set scale to n (1 to 255).
                   Multiplies the values used by move commands.

             P a,b = paint at current spot, filling with a, stopping when b.

          Substring
             X offs = where offs is VARPTR$(std::string object),
                      executes another string.
                      Note: This may cause recursion. QBasic
                      issues an "Out of stack space" error
                      when it happens.
          Value may be given as:
             = offs = where offs is VARPTR$(numeric expression),

                       Note: VARPTR$ strings in QB are three byte strings
                       of the following format:
                             b type
                             w offset
                       Where type is any of: 2% 3$ 4! 8# 20&

         */
        DrawInfo info;

        info.Color = fgc;
        info.Scale = 1;

        DoDraw(info, commands);
    }
