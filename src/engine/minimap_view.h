// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace swgb {

// Indexed minimap masks define one horizontal span per scanline. The
// painted HUD also has black border pixels, so RGB cannot recover these.
class MinimapView {
    struct Span { int left, width, diagonal=0; };
    struct Row { int y=0; float step=0,tilesPerPixel=0; };
    std::vector<Span> spans_;
    std::vector<Row> diagonals_;
    float horizontal_=0,vertical_=0;
    int size_=0;
public:
    bool load(const std::vector<uint8_t> &bmp,int height) {
        spans_.clear();
        size_=0;
        if(bmp.size()<54 || bmp[0]!='B' || bmp[1]!='M')return false;
        const auto word=[&](int i) {
            return uint32_t(bmp[i]) | (uint32_t(bmp[i+1])<<8) |
                   (uint32_t(bmp[i+2])<<16) | (uint32_t(bmp[i+3])<<24);
        };
        const auto width=word(18),offset=word(10);
        if(word(14)!=40 || !width || width>512 || word(22)!=uint32_t(height) ||
           word(26)!=0x00080001 || word(30)!=0 || offset<54 || offset>bmp.size())return false;
        const size_t stride=(width+3)&~3u;
        if(size_t(height)>(bmp.size()-offset)/stride)return false;
        std::vector<Span> rows;
        for(int y=height-1;y>=0;--y) {
            const auto start=bmp.data()+offset+stride*y;
            const auto left=std::find(start,start+width,255);
            if(left==start+width)return false;
            const auto right=std::find_if(left,start+width,[](uint8_t v){return v!=255;});
            rows.push_back({int(left-start),int(right-left)});
        }
        spans_.swap(rows);
        return true;
    }

    bool prepare(int size) {
        if(spans_.empty() || size<=0)return false;
        if(size==size_)return true;
        size_=size;
        const int count=2*size-1, height=int(spans_.size());
        diagonals_.assign(count,{});
        const float ratio=float(count)/height;
        float cursor=ratio>1 ? ratio*.5f : 0.f;
        horizontal_=0;
        for(int y=0;y<height;++y,cursor+=ratio) {
            const int d=std::min(int(cursor),count-1);
            // Preserve the two divisions in 455c6d. Rounding the reciprocal
            // only once shifts some centers by one pixel.
            const float tilesPerPixel=float(std::min(d+1,count-d))/spans_[y].width;
            const float step=1.f/tilesPerPixel;
            // Rows sharing a diagonal all use the final row's inverse scale.
            diagonals_[d]={y,step,tilesPerPixel};
            spans_[y].diagonal=d;
            horizontal_+=step;
        }
        horizontal_/=height;
        vertical_=float(height)/count;
        for(int d=1;d<count;++d)
            if(!diagonals_[d].step)diagonals_[d]=diagonals_[d-1];
        return true;
    }

    struct Bounds { int left,top,right,bottom; };
    struct Point { int x,y; };
    // Resolve a mask pixel to an original-axis tile (4572d0).
    bool pick(int x,int y,Point &tile) const {
        if(!size_ || y<0 || y>=int(spans_.size()))return false;
        const auto span=spans_[y];
        if(x<span.left || x>=span.left+span.width)return false;
        const float scale=diagonals_[span.diagonal].tilesPerPixel;
        const int offset=int((x-span.left)*scale+(scale>1.f?scale*.5f:0.f));
        const int delta=span.diagonal-(size_-1);
        // Shared diagonals can overshoot by a tile at the right edge.
        tile={std::min(size_-1,offset+std::max(-delta,0)),
              std::min(size_-1,offset+std::max(delta,0))};
        return true;
    }

    // Markers and the camera share the same quantized diagonal.
    Point center(int x,int y) const {
        x=std::clamp(x,0,size_-1);
        y=std::clamp(y,0,size_-1);
        const auto line=diagonals_[size_-1-x+y];
        return {spans_[line.y].left+int(std::min(x,y)*line.step),line.y};
    }

    // Original map axes, whole visible tiles, inclusive endpoints (4570ac).
    Bounds bounds(int x,int y,int columns,int rows) const {
        const auto p=center(x,y);
        const int half=columns/2;
        return {p.x-int(std::ceil(half*horizontal_)),p.y-int(std::ceil(rows*vertical_)),
                p.x+int((half+2)*horizontal_),p.y+int((rows+4)*vertical_)};
    }

    template<class Draw> void outline(Bounds box,Draw draw) const {
        for(int y=std::max(0,box.top);y<=box.bottom && y<int(spans_.size());++y) {
            const auto span=spans_[y];
            const int l=std::max(span.left,box.left);
            const int r=std::min(span.left+span.width-1,box.right);
            if(l>r)continue;
            if(y==box.top || y==box.bottom)draw(l,y,r-l+1);
            else {
                if(l==box.left)draw(l,y,1);
                if(r==box.right && r!=box.left)draw(r,y,1);
            }
        }
    }
};
}
