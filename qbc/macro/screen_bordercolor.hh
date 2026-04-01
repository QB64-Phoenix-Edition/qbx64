void Screen::SetBorderColor(int c)
{
    c = VerifyColor(c);
    if(graphicsmode)
    {
        unsigned npix = stride * border;
        unsigned begin1 = 0, begin2 = (GraphicsDimensions.second + border) * stride;
        for(auto& page: pages)
        {
            for(unsigned n=0; n<npix; ++n) page.GraphicsBuffer[begin1+n] = c;
            for(unsigned n=0; n<npix; ++n) page.GraphicsBuffer[begin2+n] = c;
            for(unsigned y=0; y<GraphicsDimensions.second; ++y)
            {
                unsigned begin3 = (y+border) * stride, begin4 = begin3 + GraphicsDimensions.first+border;
                for(unsigned x=0; x<border; ++x) page.GraphicsBuffer[begin3+x] = c;
                for(unsigned x=0; x<border; ++x) page.GraphicsBuffer[begin4+x] = c;
            }
        }
    }
}
