#pragma once
#include <windows.h>
#include <gdiplus.h>
#include <cmath>
#include <initializer_list>
#include <vector>

// All artwork is drawn in logical pixels, so the two landscapes stay sharp
// when the window moves between monitors with different scaling.
namespace art {
using namespace Gdiplus;
using Points = std::vector<PointF>;
inline Color rgb(unsigned c, BYTE a=255) { return Color(a, c>>16, (c>>8)&255, c&255); }
inline void box(Graphics& g, RectF r, Color c) {
    SolidBrush b(c); g.FillRectangle(&b,r);
}
inline void gradient(Graphics& g, RectF r, unsigned top, unsigned bottom) {
    LinearGradientBrush b(PointF(r.X,r.Y-1), PointF(r.X,r.GetBottom()+1),rgb(top),rgb(bottom));
    g.FillRectangle(&b,r);
}
inline void line(Graphics& g,float x,float y,float u,float v,Color c,float stroke=1) {
    Pen p(c,stroke);
    p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound);
    g.DrawLine(&p,x,y,u,v);
}
inline void circle(Graphics& g,float x,float y,float radius,Color c) {
    SolidBrush b(c); g.FillEllipse(&b,x-radius,y-radius,2*radius,2*radius);
}
inline void polygon(Graphics& g,const Points& points,Color c) {
    SolidBrush b(c); g.FillPolygon(&b,points.data(),int(points.size()));
}
inline void roundedPath(GraphicsPath& path,RectF r,float radius) {
    const float d=2*radius;
    path.AddArc(r.X,r.Y,d,d,180,90);
    path.AddArc(r.GetRight()-d,r.Y,d,d,270,90);
    path.AddArc(r.GetRight()-d,r.GetBottom()-d,d,d,0,90);
    path.AddArc(r.X,r.GetBottom()-d,d,d,90,90);
    path.CloseFigure();
}
inline void rounded(Graphics& g,RectF r,float radius,Color fill,Color border=Color(0,0,0,0),float width=1) {
    GraphicsPath path; roundedPath(path,r,radius);
    SolidBrush brush(fill); g.FillPath(&brush,&path);
    if (border.GetA()) { Pen pen(border,width); g.DrawPath(&pen,&path); }
}
inline void logo(Graphics& g,float x,float y) {
    auto state=g.Save(); g.TranslateTransform(x,y);
    polygon(g,{{1,21},{10,4},{25,4},{22,10},{14,10},{8,21}},rgb(0x73e7f6));
    polygon(g,{{9,26},{12,20},{20,20},{26,9},{33,9},{24,26}},rgb(0x9d8bff));
    g.Restore(state);
}

struct Random {
    unsigned seed;
    float next() { seed=seed*1664525u+1013904223u; return float(seed>>8)/16777216.f; }
};
inline void stars(Graphics& g,Random& random,int count,float h) {
    for (int i=0;i<count;i++) {
        float x=random.next()*296,y=random.next()*h,r=random.next();
        circle(g,x,y,0.22f+0.57f*r,rgb(0xffffff,BYTE(55+170*r)));
        if (r>.96f) {
            line(g,x-2,y,x+2,y,rgb(0xf2f6ff,150),.6f);
            line(g,x,y-2,x,y+2,rgb(0xf2f6ff,150),.6f);
        }
    }
}
inline void pine(Graphics& g,float x,float y,float h,Color c) {
    for (int i=0;i<3;i++) {
        float r=h*(.106f+.038f*i);
        float bottom=y-h*(.37f-.19f*i);
        polygon(g,{{x-r,bottom},{x,bottom-h*.53f},{x+r,bottom}},c);
    }
}
inline void lake(Graphics& g) {
    Random random{287};
    gradient(g,{-2,-1,300,94},0x174185,0x77eee7);
    stars(g,random,56,50);
    for (int i=7;i>=1;--i) circle(g,103,46,20+float(i*i),rgb(0xbcffff,12));
    circle(g,103,46,19,rgb(0xe6fffb));
    polygon(g,{{0,69},{22,51},{34,56},{52,43},{67,55},{79,49},{95,62},{121,58},
        {154,36},{166,44},{176,41},{204,59},{223,47},{266,57},{298,45},{298,94},{-1,94}},rgb(0x4295c0));
    polygon(g,{{93,62},{121,58},{154,36},{146,48},{149,47},{139,54},{134,53},{118,64}},rgb(0x89d9e4));
    polygon(g,{{-1,47},{14,42},{31,55},{47,52},{84,71},{103,67},{135,76},{170,63},{188,68},
        {215,45},{225,49},{250,32},{299,58},{299,94},{-1,94}},rgb(0x286ca4));
    polygon(g,{{178,71},{215,45},{205,58},{200,59},{189,73}},rgb(0x56afca));
    polygon(g,{{200,65},{250,32},{240,45},{235,46},{234,54},{226,58},{219,58}},rgb(0x64c6d3));
    polygon(g,{{-1,53},{28,64},{50,62},{97,84},{131,81},{150,83},{191,70},{205,72},{218,65},
        {232,67},{276,48},{298,52},{298,95},{-1,95}},rgb(0x1e5687));
    gradient(g,{-2,87,300,52},0x70e5e2,0x1551a5);
    for(int i=0;i<96;++i) {
        float y=random.next()*45, x=random.next()*296;
        line(g,x,87+y,x+random.next()*26,y+87,rgb(i%2?0xa5ffff:0x154286,75),.75f);
    }
    for (int i=0;i<18;i++) {
        float x=103+(random.next()-.5f)*(14+i), y=88+2.05f*i;
        line(g,x-8,y,x+random.next()*14,y,rgb(0xe5fffc,BYTE(225-i*10)),1.3f);
    }
    for (int side=0;side<2;side++) {
        auto state=g.Save();
        if (side) { g.TranslateTransform(296,0); g.ScaleTransform(-1,1); }
        for(int j=0;j<2;j++) {
            Color color=rgb(j?0x0a224b:0x123967);
            float w=side?(j?89.f:148.f):(j?57.f:95.f), base=j?138:94;
            Points shore{{-3,base},{-3,55}};
            for(int k=0;k<=80;k++) {
                float t=k/80.f,x=w*t;
                float y=base-(j?29.f:17.f)*(1-t)+2*std::sin(8*t);
                shore.push_back({x,y});
                float h=(j?73:26)*(1-t)*(.25f+.8f*random.next());
                if (h>3) pine(g,x,y+1,h,color);
            }
            shore.push_back({w,base+1}); shore.push_back({-3,base+1});
            polygon(g,shore,color);
        }
        g.Restore(state);
    }
    for(int i=0;i<3;i++) {
        float x=151+i*10.f,y=i==1?19:23;
        line(g,x-3,y,x,y+1.9f,rgb(0x0f3668),1.1f);
        line(g,x+3,y-.5f,x,y+1.9f,rgb(0x0f3668),1.1f);
    }
}

inline void arcade(Graphics& g) {
    Random random{916};
    gradient(g,{-2,-2,300,58},0x241260,0x8324bc);
    gradient(g,{-2,54,300,42},0x8324bc,0xff609d);
    stars(g,random,88,64);
    for(int i=9;i>0;i--) circle(g,148,66,38+float(i*i),rgb(0xff68ae,13));
    {
        auto state=g.Save();
        GraphicsPath sun; sun.AddEllipse(109.f,22.f,78.f,78.f);
        g.SetClip(&sun,CombineModeIntersect);
        LinearGradientBrush light(PointF(148,22),PointF(148,99),rgb(0xffef9c),rgb(0xff428a));
        g.FillRectangle(&light,107.f,21.f,82.f,32.f);
        for(int i=0;i<8;i++) g.FillRectangle(&light,107.f,54.f+i*6.f,82.f,4.9f-i*.47f);
        g.Restore(state);
    }
    for (int side=0;side<2;side++) {
        auto state=g.Save();
        if (side) { g.TranslateTransform(296,0); g.ScaleTransform(-1,1); }
        Points ridge{{-2,54},{22,48},{35,59},{59,51},{86,72},{93,68},{115,79},{130,76},{163,94},{-2,94}};
        polygon(g,ridge,rgb(0x7525a7));
        for(size_t i=1;i+1<ridge.size();i++)
            line(g,ridge[i-1].X,ridge[i-1].Y,ridge[i].X,ridge[i].Y,rgb(0xea76f9),.75f);
        Points peaks = side?Points{{-1,45},{20,59},{44,38},{63,56},{69,54},{94,75},{105,73},{144,94}}:
                           Points{{-1,57},{15,62},{38,44},{52,58},{66,60},{83,76},{96,70},{138,94}};
        for(size_t i=1;i<peaks.size();i++) {
            auto a=peaks[i-1],b=peaks[i];
            PointF c{a.X-32,95},d{b.X-32,95};
            polygon(g,{a,b,d,c},rgb(a.Y>b.Y?0x251560:0x391486));
            line(g,a.X,a.Y,b.X,b.Y,rgb(0xff74f3),1.25f);
            line(g,b.X,b.Y,d.X,d.Y,rgb(0xb23dff),.9f);
            line(g,a.X,a.Y,d.X,d.Y,rgb(0x9952ff,185),.8f);
            line(g,(a.X+c.X)/2,(a.Y+c.Y)/2,(b.X+d.X)/2,(b.Y+d.Y)/2,rgb(0x9755ff,170),.8f);
        }
        polygon(g,{{-2,68},{35,78},{52,73},{78,88},{95,86},{121,95},{-2,95}},rgb(0x1d104e));
        g.Restore(state);
    }
    gradient(g,{-2,94,300,44},0x431378,0x130f37);
    for(int i=-14;i<=14;++i) line(g,148+i*9.f,94,148+i*49.f,140,rgb(0xa363ff,200),.9f);
    for (float y : {95.f,97.f,100.f,104.f,110.f,119.f,132.f})
        line(g,-1,y,297,y,rgb(0xce63ff,220),.95f);
    line(g,0,94,296,94,rgb(0xff87dd),1.5f);
    for (int i=0;i<6;i++) {
        float w=34-i*4.f;
        line(g,148-w,94.f+i*2,148+w,94.f+i*2,rgb(0xff83c9,BYTE(160-i*26)),1.5f);
    }
}
} // namespace art
