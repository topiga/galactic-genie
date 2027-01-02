// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#ifdef __APPLE__
#include <CoreText/CoreText.h>
#ifdef SWGB_FREETYPE
#include <ft2build.h>
#include FT_FREETYPE_H
#include <climits>
#include <cstring>
#endif
#include <map>
#include <array>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include "../../render/renderer.h"

namespace desktop {
// Cache complete UTF-8 labels so CoreText keeps kerning and accented glyphs.
class NativeText {
public:
    enum class Spacing { DeviceWidths, DrawText };
    enum class Baseline { Typographic, Device };
private:
    struct Label { swgb::Texture *texture; int width, height, lineHeight; uint64_t lastUse; };
    uint64_t clock_=0;
    swgb::Renderer &renderer_;
    std::map<std::string,Label> labels_;
    std::string family_;
    bool integerAdvances_;
    Baseline baseline_;
    Spacing spacing_;
#ifdef SWGB_FREETYPE
    FT_Library hintLibrary_=nullptr;
    std::map<std::string,FT_Face> hintFaces_;

    FT_Face hintedFace(CTFontRef font,int pixels) {
        char name[256],path[PATH_MAX];
        auto ps=CTFontCopyPostScriptName(font);
        const bool named=ps && CFStringGetCString(ps,name,sizeof(name),kCFStringEncodingUTF8);
        if(ps) CFRelease(ps);
        if(!named) return nullptr;
        auto found=hintFaces_.find(name);
        if(found==hintFaces_.end()) {
            auto url=static_cast<CFURLRef>(CTFontCopyAttribute(font,kCTFontURLAttribute));
            const bool local=url && CFURLGetFileSystemRepresentation(url,true,reinterpret_cast<UInt8 *>(path),sizeof(path));
            if(url) CFRelease(url);
            FT_Face face=nullptr;
            if(local && (hintLibrary_ || !FT_Init_FreeType(&hintLibrary_))) {
                FT_Long count=1;
                for(FT_Long index=0;index<count;++index) {
                    if(FT_New_Face(hintLibrary_,path,index,&face)) {face=nullptr;break;}
                    count=face->num_faces;
                    const char *postscript=FT_Get_Postscript_Name(face);
                    if(postscript && std::string(postscript)==name) break;
                    FT_Done_Face(face);face=nullptr;
                }
            }
            found=hintFaces_.emplace(name,face).first;
        }
        FT_Face face=found->second;
        return face && !FT_Set_Pixel_Sizes(face,0,pixels) ? face : nullptr;
    }

    // In Arial strikes without device widths, GDI rounds the design
    // advance for composite letters and horizontal bars. Hinting the
    // base letter or the bar's endpoints can shift a whole label.
    static bool useDesignAdvance(FT_Face face,CGGlyph glyph) {
        if(FT_Load_Glyph(face,glyph,FT_LOAD_NO_RECURSE))return false;
        const auto &slot=*face->glyph;
        if(slot.format==FT_GLYPH_FORMAT_COMPOSITE)return true;
        const auto &o=slot.outline;
        if(slot.format!=FT_GLYPH_FORMAT_OUTLINE || o.n_contours!=1 || o.n_points!=4 ||
           slot.metrics.width<=slot.metrics.height)return false;
        for(int i=0;i<4;++i) {
            const auto &a=o.points[i],&b=o.points[(i+1)%4];
            if(FT_CURVE_TAG(o.tags[i])!=FT_CURVE_TAG_ON || (a.x!=b.x && a.y!=b.y))return false;
        }
        return true;
    }

    // Keep Core Text's shaping and device advances. Render the hinted
    // monochrome outline at its integer baseline when the local face allows it.
    static bool drawMonoGlyph(FT_Face face,CGGlyph glyph,CGPoint position,
                              std::vector<uint8_t> &rgba,int width,int height) {
        if(FT_Load_Glyph(face,glyph,FT_LOAD_TARGET_MONO | FT_LOAD_MONOCHROME))
            return false;
        if(face->glyph->format==FT_GLYPH_FORMAT_OUTLINE) {
            auto &outline=face->glyph->outline;
            const auto pixels=face->size->metrics.y_ppem;
            if(pixels==28)outline.flags|=FT_OUTLINE_HIGH_PRECISION;
            else if(face->family_name && std::strcmp(face->family_name,"Arial")==0) {
                const bool bold=face->style_flags & FT_STYLE_FLAG_BOLD;
                // GDI favors finer subdivision on curved bold headings.
                // Keep near-straight joins with only one or two controls
                // on the default grid at 24 px to avoid rounding diagonals.
                if(bold && pixels>=24 && pixels<=27) {
                    const int minControls=pixels==24 ? 3 : 1;
                    int controls=0;
                    for(int i=0;i<outline.n_points;++i)
                        if(FT_CURVE_TAG(outline.tags[i])!=FT_CURVE_TAG_ON && ++controls==minControls) {
                            outline.flags|=FT_OUTLINE_HIGH_PRECISION;
                            break;
                        }
                }
                // The second dropout pass adds ink absent from GDI in
                // small bold labels and 19–21 px menu text.
                if((bold && pixels==12) || (pixels>=19 && pixels<=21))
                    outline.flags|=FT_OUTLINE_SINGLE_PASS;
            }
        }
        if(FT_Render_Glyph(face->glyph,FT_RENDER_MODE_MONO))return false;
        const auto &bitmap=face->glyph->bitmap;
        if(!bitmap.width || !bitmap.rows)return true;
        if(bitmap.pixel_mode!=FT_PIXEL_MODE_MONO || !bitmap.buffer)return false;
        const int left=int(position.x)+face->glyph->bitmap_left;
        const int top=height-int(position.y)-face->glyph->bitmap_top;
        for(int y=std::max(0,-top);y<std::min(int(bitmap.rows),height-top);++y) {
            const auto *row=bitmap.buffer+y*bitmap.pitch;
            for(int x=std::max(0,-left);x<std::min(int(bitmap.width),width-left);++x) {
                if(row[x/8] & (0x80>>(x%8)))
                    std::fill_n(rgba.data()+4*(size_t(top+y)*width+size_t(left+x)),4,255);
            }
        }
        return true;
    }
#endif
    static unsigned word(const uint8_t *p) {return (unsigned(p[0])<<8)|p[1];}
    static int deviceLineHeight(CTFontRef font,int pixels,int fallback,int *deviceAscent=nullptr) {
        auto table=CTFontCopyTable(font,kCTFontTableVDMX,kCTFontTableOptionNoOptions);
        if(!table) return fallback;
        const auto *data=CFDataGetBytePtr(table);
        const size_t size=CFDataGetLength(table);
        int height=fallback;
        if(size>=6 && word(data+4)<=(size-6)/6) {
            const size_t ratios=word(data+4);
            for(size_t i=0;i<ratios;++i) {
                const auto ratio=data+6+4*i;
                if(ratio[1]!=1 || ratio[2]!=1 || ratio[3]!=1) continue;
                const size_t offset=word(data+6+4*ratios+2*i);
                if(offset+4>size) continue;
                const size_t rows=word(data+offset);
                if(rows>(size-offset-4)/6) continue;
                for(size_t j=0;j<rows;++j) {
                    const auto row=data+offset+4+6*j;
                    if(int(word(row))==pixels) {
                        if(deviceAscent)*deviceAscent=int16_t(word(row+2));
                        height=int16_t(word(row+2))-int16_t(word(row+4));
                        break;
                    }
                }
                break;
            }
        }
        CFRelease(table);
        return height;
    }
public:
    explicit NativeText(swgb::Renderer &renderer,bool integerAdvances=false,
                        Baseline baseline=Baseline::Typographic, Spacing spacing=Spacing::DeviceWidths)
        : renderer_(renderer), integerAdvances_(integerAdvances), baseline_(baseline), spacing_(spacing) {}
    ~NativeText() {
        clear();
#ifdef SWGB_FREETYPE
        if(hintLibrary_) FT_Done_FreeType(hintLibrary_);
#endif
    }
    void clear() { for(auto &entry:labels_) if(entry.second.texture) renderer_.destroyTexture(entry.second.texture); labels_.clear(); }
    void family(const std::string &name) { clear(); family_=name; }
    const Label &label(const std::string &value,int pixels,bool bold,bool monochrome=false,bool measureOnly=false,bool struck=false) {
        const std::string key=std::to_string(pixels)+(struck?"S:":"")+(monochrome?"M:":"")+(bold?"B:":"N:")+value;
        auto found=labels_.find(key);
        ++clock_;
        if(found!=labels_.end()) {
            found->second.lastUse=clock_;
            if(measureOnly || found->second.texture)return found->second;
        } else if(labels_.size()>=256) {
            // Page changes should not evict captions shared with the next page.
            const auto oldest=std::min_element(labels_.begin(),labels_.end(),[](const auto &a,const auto &b) {
                return a.second.lastUse<b.second.lastUse;
            });
            if(oldest->second.texture)renderer_.destroyTexture(oldest->second.texture);
            labels_.erase(oldest);
        }
        auto name=CFStringCreateWithCString(nullptr,family_.c_str(),kCFStringEncodingUTF8);
        auto base=CTFontCreateWithName(name,pixels,nullptr);
        auto resolved=CTFontCopyFamilyName(base);
        const bool matches=CFStringCompare(name,resolved,kCFCompareCaseInsensitive)==kCFCompareEqualTo;
        CFRelease(resolved); CFRelease(name);
        if(!matches) { CFRelease(base); throw std::runtime_error("Original interface font unavailable: "+family_); }
        auto font=bold?CTFontCreateCopyWithSymbolicTraits(base,0,nullptr,kCTFontBoldTrait,kCTFontBoldTrait):nullptr;
        if(!font) font=static_cast<CTFontRef>(CFRetain(base));
        CFRelease(base);
        auto string=CFStringCreateWithCString(nullptr,value.c_str(),kCFStringEncodingUTF8);
        if(!string) { CFRelease(font); throw std::runtime_error("Invalid UTF-8 interface label"); }
        const void *keys[]={kCTFontAttributeName,kCTForegroundColorFromContextAttributeName};
        const void *values[]={font,kCFBooleanTrue};
        auto attributes=CFDictionaryCreate(nullptr,keys,values,2,&kCFTypeDictionaryKeyCallBacks,&kCFTypeDictionaryValueCallBacks);
        auto attributed=CFAttributedStringCreate(nullptr,string,attributes);
        auto line=CTLineCreateWithAttributedString(attributed);
        CGFloat ascent=0,descent=0;
        double advance=CTLineGetTypographicBounds(line,&ascent,&descent,nullptr);
        struct GlyphRun {
            CTFontRef font;
            std::vector<CGGlyph> glyphs;
            std::vector<CGPoint> positions;
        };
        std::vector<GlyphRun> runs;
        if(integerAdvances_) {
            // The original GDI panel advances and wraps at whole glyph widths.
            advance=0;
            const auto shaped=CTLineGetGlyphRuns(line);
            for(CFIndex i=0;i<CFArrayGetCount(shaped);++i) {
                auto run=static_cast<CTRunRef>(CFArrayGetValueAtIndex(shaped,i));
                const auto count=CTRunGetGlyphCount(run);
                if(!count) continue;
                GlyphRun row{static_cast<CTFontRef>(CFDictionaryGetValue(CTRunGetAttributes(run),kCTFontAttributeName)),{},{}};
                row.glyphs.resize(count);row.positions.resize(count);
                std::vector<CGSize> widths(count);
                const auto all=CFRangeMake(0,0);
                CTRunGetGlyphs(run,all,row.glyphs.data());
                CTRunGetPositions(run,all,row.positions.data());
                CTRunGetAdvances(run,all,widths.data());
                // TrueType's hdmx table records Windows device widths at a particular ppem.
                auto metrics=CTFontCopyTable(row.font,kCTFontTableHdmx,kCTFontTableOptionNoOptions);
                const uint8_t *deviceWidths=nullptr;
                size_t glyphCount=0;
                if(metrics && CFDataGetLength(metrics)>=8) {
                    const uint8_t *data=CFDataGetBytePtr(metrics);
                    const size_t size=CFDataGetLength(metrics), records=(size_t(data[2])<<8)|data[3];
                    const size_t stride=(size_t(data[4])<<24)|(size_t(data[5])<<16)|(size_t(data[6])<<8)|data[7];
                    if(data[0]==0 && data[1]==0 && stride>=2 && records<=(size-8)/stride)
                        for(size_t n=0;n<records;++n) {
                            const auto record=data+8+n*stride;
                            if(record[0]==pixels) {deviceWidths=record+2;glyphCount=stride-2;break;}
                        }
                }
#ifdef SWGB_FREETYPE
                // GDI grid-fits the TrueType advance when hdmx omits this pixel size.
                auto hinted=deviceWidths && spacing_!=Spacing::DrawText ? nullptr : hintedFace(row.font,pixels);
                const bool arial=hinted && hinted->family_name && hinted->units_per_EM &&
                                 std::strcmp(hinted->family_name,"Arial")==0;
#endif
                // DrawText applies whole-pixel pair adjustments to instruction
                // lines. TextOut labels retain their unkerned device advances.
                for(CFIndex j=0;j<count;++j) {
#ifdef SWGB_FREETYPE
                    if(j && spacing_==Spacing::DrawText && hinted && hinted->units_per_EM && FT_HAS_KERNING(hinted)) {
                        FT_Vector delta{};
                        if(!FT_Get_Kerning(hinted,row.glyphs[j-1],row.glyphs[j],FT_KERNING_UNSCALED,&delta))
                            advance+=std::round(double(delta.x)*pixels/hinted->units_per_EM);
                    }
#endif
                    row.positions[j].x=2+advance;
                    if(deviceWidths && row.glyphs[j]<glyphCount)
                        advance+=deviceWidths[row.glyphs[j]];
#ifdef SWGB_FREETYPE
                    else if(arial && useDesignAdvance(hinted,row.glyphs[j]))
                        advance+=std::round(double(hinted->glyph->metrics.horiAdvance)*pixels/hinted->units_per_EM);
                    else if(hinted && !FT_Load_Glyph(hinted,row.glyphs[j],FT_LOAD_TARGET_MONO))
                        advance+=hinted->glyph->advance.x/64;
#endif
                    else advance+=std::round(widths[j].width);
                }
                if(metrics) CFRelease(metrics);
                runs.push_back(std::move(row));
            }
        }
        const int width=std::max(1,int(std::ceil(advance))+4);
        const int height=std::max(1,int(std::ceil(ascent+descent))+4);
        int baseline=int(std::lround(ascent));
        const int lineHeight=integerAdvances_ ? deviceLineHeight(font,pixels,height-4,&baseline) : height-4;
        const auto release=[&]() {
            CFRelease(line); CFRelease(attributed); CFRelease(attributes); CFRelease(string); CFRelease(font);
        };
        // Wrapping and clipping probe many prefixes that are never displayed.
        // Keep only their metrics. A later draw promotes the same cache entry.
        if(measureOnly) {
            release();
            return labels_.emplace(key,Label{nullptr,width,height,lineHeight,clock_}).first->second;
        }
        std::vector<uint8_t> rgba(size_t(width)*height*4,0);
        auto space=CGColorSpaceCreateDeviceRGB();
        auto context=CGBitmapContextCreate(rgba.data(),width,height,8,width*4,space,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
        CGColorSpaceRelease(space);
        if(context) {
            if(monochrome) CGContextSetShouldAntialias(context,false);
            CGContextSetRGBFillColor(context,1,1,1,1);
            if(integerAdvances_) {
                // HUD labels use the same device ascent for glyphs and
                // strikeout. Core Graphics measures y from the bottom.
                const CGFloat origin=baseline_==Baseline::Device ? height-2-baseline : 2+descent;
                for(auto &run:runs) {
                    for(auto &position:run.positions)position.y+=origin;
#ifdef SWGB_FREETYPE
                    if(auto face=monochrome?hintedFace(run.font,pixels):nullptr) {
                        for(size_t j=0;j<run.glyphs.size();++j)
                            if(!drawMonoGlyph(face,run.glyphs[j],run.positions[j],rgba,width,height))
                                CTFontDrawGlyphs(run.font,&run.glyphs[j],&run.positions[j],1,context);
                        continue;
                    }
#endif
                    CTFontDrawGlyphs(run.font,run.glyphs.data(),run.positions.data(),run.glyphs.size(),context);
                }
            } else {
                CGContextSetTextPosition(context,2,2+descent);
                CTLineDraw(line,context);
            }
            CGContextRelease(context);
        }
        // GDI positions the strike relative to the device ascent. Round
        // the OS/2 position and thickness separately at the requested size.
        if(struck) {
            int offset=std::lround(pixels*0.25),stroke=1;
            if(auto table=CTFontCopyTable(font,kCTFontTableOS2,kCTFontTableOptionNoOptions)) {
                const auto units=CTFontGetUnitsPerEm(font);
                if(units && CFDataGetLength(table)>=30) {
                    const auto *data=CFDataGetBytePtr(table);
                    const double scale=double(pixels)/units;
                    stroke=std::max(1,int(std::lround(int16_t(word(data+26))*scale)));
                    offset=std::lround(int16_t(word(data+28))*scale);
                }
                CFRelease(table);
            }
            const int top=2+baseline-offset;
            for(int y=std::max(0,top);y<std::min(height,top+stroke);++y)
                for(int x=2;x<width-2;++x)rgba[(size_t(y)*width+x)*4+3]=255;
        }
        release();
        if(!context) throw std::runtime_error("Cannot rasterize interface label");
        std::vector<uint8_t> alpha(size_t(width)*height);
        for(int y=0;y<height;++y) for(int x=0;x<width;++x)
            alpha[size_t(y)*width+x]=rgba[(size_t(y)*width+x)*4+3];
        return labels_.insert_or_assign(key,Label{renderer_.createMaskTexture(width,height,alpha.data()),width,height,lineHeight,clock_}).first->second;
    }
    int height(const std::string &value,int pixels=11,bool bold=true,bool monochrome=false) { return label(value,pixels,bold,monochrome,true).lineHeight; }
    int width(const std::string &value,int pixels=11,bool bold=true,bool monochrome=false) { return label(value,pixels,bold,monochrome,true).width-4; }
    void draw(const std::string &value,float x,float y,bool bright,int pixels=11,bool bold=true,bool focus=false,const std::array<uint8_t,3> &focusColor={102,152,203}) {
        drawColored(value,x,y,focus?focusColor[0]:bright?255:140,
                    focus?focusColor[1]:bright?255:150,focus?focusColor[2]:bright?255:160,pixels,bold);
    }
    void drawStatistics(const std::string &value,float x,float y,uint8_t red,uint8_t green,uint8_t blue,
                        int pixels,float scale,bool struck) {
        const auto &l=label(value,pixels,true,true,false,struck);
        const swgb::Quad q{x-2/scale,y-2/scale,l.width/scale,l.height/scale,0,0,float(l.width),float(l.height)};
        // F4 paints four diagonals. The composited row starts one pixel
        // before the origin, even for glyphs with a negative left bearing.
        for(int dx:{-1,1})for(int dy:{-1,1}) {
            auto edge=q;
            edge.x+=dx/scale;edge.y+=dy/scale;
            if(dx<0) {
                edge.x=x-1/scale;
                edge.u0=2;
                edge.w=(l.width-2)/scale;
            }
            renderer_.drawTinted(l.texture,edge,0,0,0,255);
        }
        renderer_.drawTinted(l.texture,q,red,green,blue,255);
    }
    void drawColored(const std::string &value,float x,float y,uint8_t red,uint8_t green,uint8_t blue,
                     int pixels,bool bold,float scale=1,bool drawShadow=true,float shadowX=1,bool monochrome=false,int clipBottom=-1,bool struck=false) {
        const auto &l=label(value,pixels,bold,monochrome,false,struck);
        swgb::Quad q{x-2/scale,y-2/scale,l.width/scale,l.height/scale,0,0,float(l.width),float(l.height)};
        auto shadow=q; shadow.x+=shadowX/scale; shadow.y+=1/scale;
        // Crop the quad and texture together. The same cached glyph run may
        // also be drawn in an unrestricted control elsewhere.
        auto draw=[&](swgb::Quad quad,uint8_t r,uint8_t g,uint8_t b) {
            if(clipBottom>=0 && quad.y+quad.h>clipBottom) {
                if(quad.y>=clipBottom)return;
                quad.h=clipBottom-quad.y;
                quad.v1=quad.h*scale;
            }
            renderer_.drawTinted(l.texture,quad,r,g,b,255);
        };
        if(drawShadow)draw(shadow,0,0,0);
        draw(q,red,green,blue);
    }
};
}
#endif
