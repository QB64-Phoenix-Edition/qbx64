#include "macro/screen_graphics.hh"

void Screen::UpdateViewAndWindow()
{
    // If VIEW screen is active, the window applies to entire screen;
    // otherwise it applies to entire screen
    float xspan = gfx_view_screen ? (gfx_view.second.first - gfx_view.first.first)
                                  : (GraphicsDimensions.first-1);
    float yspan = gfx_view_screen ? (gfx_view.second.second - gfx_view.first.second)
                                  : (GraphicsDimensions.second-1);
    float xbegin = gfx_view_screen ? gfx.view.first.first  : 0;
    float ybegin = gfx_view_screen ? gfx.view.first.second : 0;

    // When gfx_window_set:
    //
    // out_x = (x - windowx0) * xspan / (windowx1-windowx0) + xbegin
    //       = x * xspan / (windowx1-windowx0) + (xbegin - windowx0 * xspan / (windowx1-windowx0))
    //
    // out_y = (y - windowx0) * yspan / (windoxy1-windowy0) + ybegin
    //       = y * yspan / (windowy1-windowy0) + (ybegin - windowy0 * yspan / (windowy1-windowy0))
    //
    // When not set:
    //
    // out_x = x + xbegin
    // out_y = y + ybegin

    if(gfx_window_set)
    {
        gfx_coordinate_mul.first = xspan / (gfx_window.second.first - gfx_window.first.first);
        gfx_coordinate_add.first = xbegin - gfx_window.first.first * gfx_coordinate_mul.first;
        gfx_coordinate_mul.second = yspan / (gfx_window.second.second - gfx_window.first.second);
        gfx_coordinate_add.second = ybegin - gfx_window.first.second * gfx_coordinate_mul.second;
    }
    else
    {
        gfx_coordinate_mul = {1.f, 1.f};
        gfx_coordinate_add = {xbegin,ybegin};
    }
    gfx_coordinate_transformation_needed =
        gfx_coordinate_mul.first  != 1.f
     || gfx_coordinate_mul.second != 1.f
     || gfx_coordinate_add.first  != 0.f
     || gfx_coordinate_add.second != 0.f;
}
