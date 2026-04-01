    class Screen::CircleRenderer
    {
        bool scaling_x;
        int integ_aspect;    // aspectr
        unsigned num_points; // cnpnts

        int centerline_from_start; //0=no need, 1=will need, 2=done
        int centerline_from_end;   // -"-
        int centerx, centery;

        bool angles_specified;
        bool plot_when_between; // cplotf
        int startcount; // cstcnt
        int endcount;   // cencnt

        int radius;

        Screen* scrn;
    public:
        CircleRenderer(int cx,int cy, int rad, Screen* s)
            : scaling_x(false),
              integ_aspect(256.0),
              num_points( (int)(0.5 + radius * (sqrt(2) / 2.0)) ),
              centerline_from_start(0),
              centerline_from_end(0),
              centerx(cx), centery(cy),
              angles_specified(false),
              plot_when_between(false), startcount(0), endcount(0),
              radius(rad),
              scrn(s)
        {
            SetAspect( s->GetAspect() );
        }

        void SetBeginAngle(float start)
        {
            angles_specified = true;
            endcount = 65535; // infinite end count
            startcount = AngleCalc(start, centerline_from_start);
            plot_when_between = true; // polarity counterclockwise
        }
        void SetEndAngle(float end)
        {
            angles_specified = true;
            endcount = AngleCalc(end, centerline_from_end);
            plot_when_between = true; // polarity counterclockwise
        }
        void SetAspect(float aspect)
        {
            scaling_x = aspect > 1.0;
            if(scaling_x) aspect = 1.0 / aspect;

            integ_aspect = int(256.0 / aspect);
            if((integ_aspect & 0xFF) == 0 && (integ_aspect & 0xFF00))
                integ_aspect = 0x100 + (integ_aspect & 0xFF);
            else
                integ_aspect &= 0xFF; // aspectr
        }
        void Render(unsigned color)
        {
            if(radius < 0) B_ERROR(5);
            scrn->ValidateColor(color);

            // if window scaling is used, radius will be scaled by X coordinate
            //   i.e. multiplied by viewwidth / windowwidth

            // If aspect = 1:
            //   width=radius
            //  height=radius

            // If aspect <= 0:
            //   width=radius
            //   height=radius * (1-frac(abs(aspect)))

            // If aspect < 1
            //   width=radius
            //  height=radius * aspect

            // If aspect > 1
            //   width=radius / aspect
            //  height=radius

            if(startcount >= endcount)
            {
                std::swap(startcount, endcount);
                std::swap(centerline_from_start, centerline_from_end);
                plot_when_between = false; // polarity clockwise?
            }
            if(startcount == endcount
            && (centerline_from_start || centerline_from_end))
                centerline_from_start = centerline_from_end = 1; // set both checks

            int x = radius, y = 0, sum = 1 - radius;
            for(;; ++y)
            {
                CirclePlot8(x,y, color);
                if(y >= x) break;
                if(sum > 0) { sum -= 2*(x-1); }
                else        { sum += 2*y + 3; }
            }
        }
    private:
        bool CenterLine(int pointx,int pointy, int& flag, unsigned color) const
        {
            if(flag == 0) return true; // normal point
            if(flag == 2) return false; // already plotted
            flag = 2;
            scrn->Line(centerx, centery, pointx,pointy, color);
            return false; // don't need to plot anymore
        }

        void CirclePlot4(unsigned octantpointcount,
                         unsigned circlepointcount,
                         int x_1, int y_1, int x_2, int y_2,
                         unsigned color)
        {
            for(unsigned a=4; ; )
            {
                int pointx = x_1 + centerx;
                int pointy = y_1 + centery;

                bool do_plot = true;

                if(angles_specified)
                {
                    int bx = circlepointcount;
                    circlepointcount = num_points * 2 + bx;
                    bx += octantpointcount;

                    if(bx == startcount) // at starting point?
                    {
                        // line at starting point
                        do_plot = CenterLine(pointx,pointy, centerline_from_start, color);
                    }
                    else if(bx == endcount) // at end point?
                    {
                        // line at ending point
                        do_plot = CenterLine(pointx,pointy, centerline_from_end, color);
                    }
                    else
                        do_plot = (bx >= startcount && bx < endcount)
                                ? plot_when_between
                                : !plot_when_between;
                }
                if(do_plot)
                {
                    scrn->SetPixel(pointx,pointy, color);
                }
                if(--a == 0) break;

                std::swap(x_1,y_2); x_1=-x_1;
                std::swap(y_1,x_2); y_1=-y_1;
            }
        }
        void CirclePlot8(int x,int y, unsigned color)
        {
            unsigned octantpointcount = y; // cpcnt
            unsigned circlepointcount = 0; // cpcnt8

            int y_scaled = (y * integ_aspect + 128) >> 8;
            int x_scaled = (x * integ_aspect + 128) >> 8;

            if(scaling_x)
                { std::swap(x, x_scaled);
                  std::swap(y, y_scaled); }

            int x_1 = x_scaled, y_1 = y; // dx>si,    di>di
            int y_2 = y_scaled, x_2 = x; // bx>cxoff, si>cyoff

            CirclePlot4(octantpointcount,
                        circlepointcount,
                        x_1, -y_1,  x_2, y_2, color); // (x,-sy), (-y,-sx), (-x,sy), (y,-sx)
             /*
                      0    1    2    3
              x_1:   x_1 -y_2 -x_1  y_2
              y_1:  -y_1 -x_2  y_1  x_2
              x_2:   x_2 -y_1 -x_2  y_1
              y_2:   y_2  x_1 -y_2 -x_1
             */

            circlepointcount = num_points;
            octantpointcount = circlepointcount - octantpointcount;

            CirclePlot4(octantpointcount,
                        circlepointcount,
                        y_2, -x_2, y_1,  x_1, color); // (y,-sx), (-x,-sx), (-y,sx), (x,sy)
             /*
                      0    1    2    3
              x_1:   y_2 -x_1  -y_2  x_1
              y_1:  -x_2 -y_1   x_2  y_1
              x_2:   y_1 -x_2  -y_1  x_2
              y_2:   x_1  y_2  -x_1 -y_2
             */
        }

        int AngleCalc(float angle, int& centerline)
        {
            const float pi    = 3.141592653f;
            const float pi2   = 2*pi;
            const float pirp4 = 4/pi;

            if(angle < 0) { centerline=1; angle=-angle; }
            if(angle > pi2) B_ERROR(5);

            int octant = 1 + (int)(angle * pirp4);

            int scaledcountbase = (octant &~ 1) * num_points;

            float angle_val = std::fabs((octant & 2) ? cos(angle) : cos(angle));
            return (int)(0.5 + radius*angle_val + scaledcountbase);
        }
    };

    void B_CIRCLE(std::pair<int,int> coord, float radius, int color=-1, float start=-1.f,float end=-1.f,float aspect=-1.f)
    {
        int scaled_radius = radius;
        Screen::CircleRenderer r(coord.first,coord.second, scaled_radius, &*CurScreen);
        if(start  != -1.f) r.SetBeginAngle(start);
        if(end    != -1.f) r.SetEndAngle(end);
        if(aspect != -1.f) r.SetAspect(aspect);
        if(color==-1) color=CurScreen->GetFGC();
        r.Render(color);
    }
