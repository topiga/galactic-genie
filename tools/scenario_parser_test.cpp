// SPDX-License-Identifier: GPL-3.0-or-later
// Usage: scenario_parser_test <original five-unit editor SC1> <older SCX> [more SC1 files]
// Original game files stay outside the repository.
#include "../src/core/scenario.h"
#include "../src/core/genie_dat.h"
#include <zlib.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
static void check(bool ok,const char *message){if(!ok)throw std::runtime_error(message);}
static std::vector<uint8_t> read(const char *path){std::ifstream f(path,std::ios::binary);check(bool(f),"Open scenario");return {(std::istreambuf_iterator<char>(f)),{}};}
static uint32_t word(const std::vector<uint8_t>&b,size_t p){check(p+4<=b.size(),"Read fixture word");uint32_t v;std::memcpy(&v,b.data()+p,4);return v;}
static void put(std::vector<uint8_t>&b,size_t p,uint32_t v){check(p+4<=b.size(),"Write fixture word");std::memcpy(b.data()+p,&v,4);}
static std::vector<uint8_t> pack(const std::vector<uint8_t>&file,const std::vector<uint8_t>&body){
 const size_t offset=8+word(file,4);std::vector<uint8_t> out(file.begin(),file.begin()+offset),compressed(compressBound(body.size()));z_stream z{};
 check(deflateInit2(&z,Z_BEST_SPEED,Z_DEFLATED,-MAX_WBITS,8,Z_DEFAULT_STRATEGY)==Z_OK,"Initialize fixture compression");z.next_in=const_cast<Bytef*>(body.data());z.avail_in=body.size();z.next_out=compressed.data();z.avail_out=compressed.size();const int result=deflate(&z,Z_FINISH);const size_t size=z.total_out;deflateEnd(&z);check(result==Z_STREAM_END,"Compress fixture");out.insert(out.end(),compressed.begin(),compressed.begin()+size);return out;
}
int main(int argc,char**argv){if(argc<3)return 2;try{
 const auto editor=read(argv[1]);swgb::Scenario s;std::string error;check(s.load(editor,&error),error.c_str());
 check(std::fabs(s.playerDataVersion-1.30f)<.0001f&&s.map.width==144&&s.map.height==144,"Original editor version and map dimensions");
 check(s.units.size()==5&&s.nextUnitId==5,"All five editor units retained");
 for(const auto &player:s.players)check(player.aiName=="RandomGame"&&player.aiSource.empty()&&player.aiType==1,
     "Original editor standard AI name and type retained without invented embedded source");
 const float xs[]={70.5f,69.5f,68.5f,71.5f,70.5f},ys[]={71.5f,72.5f,73.5f,73.5f,74.5f};
 for(size_t i=0;i<5;++i){const auto&u=s.units[i];check(u.spawnId==i&&u.unitId==329&&u.player==(i<3?1:2)&&u.x==xs[i]&&u.y==ys[i]&&u.state==2,"Original owner, ID0, prototype and position retained");}
 for(size_t p=0;p<2;++p){check(s.players[p].civilization==1&&s.players[p].active,"Both Empire players loaded");for(float r:s.players[p].resources)check(r==0,"Original zero resources");}
 const size_t offset=8+word(editor,4);std::vector<uint8_t> body;check(swgb::dat::inflateRaw({editor.begin()+offset,editor.end()},body,&error),error.c_str());
 // All sixteen fixed names precede the table of language resources.
 auto named=body;
 const size_t names=8+16*256;
 put(named,names,48800);
 put(named,names+4,UINT32_MAX);
 put(named,names+15*4,48805);
 const auto editorName=s.players[0].name;
 check(s.load(pack(editor,named),&error),error.c_str());
 check(s.players[0].name==editorName && s.players[0].nameStringId==48800 &&
       s.players[1].nameStringId==-1 && s.players[15].nameStringId==48805,
       "Preserve the editor name and signed player string IDs including unused slots");
 const uint8_t marker[]={0x9d,0xff,0xff,0xff};auto it=std::search(body.begin(),body.end(),std::begin(marker),std::end(marker));check(it!=body.end(),"Find editor resource separator");const size_t resourceOffset=size_t(it-body.begin())+4;
 check(word(body,resourceOffset+16*6*4)==0xffffff9d,"Exactly six resource fields precede victory separator");
 // The original editor fixture has a zero header field but specifies Conquest
 // in the body. Changing only that field must also select the other modes.
 const size_t victoryMode=resourceOffset+16*6*4+4+7*4;
 check(word(body,victoryMode)==1 && s.victoryType==1,"Read Conquest from the editor victory block");
 const int expectedModes[]={0,1,3,2,4,4};
 for(uint32_t mode=0;mode<6;++mode){
     auto variant=body;
     put(variant,victoryMode,mode);
     check(s.load(pack(editor,variant),&error),error.c_str());
     check(s.victoryType==expectedModes[mode],"Map scenario mode to the original world victory setting");
 }
 // The editor writes sixteen counts followed by sixty ID slots per player in each table.
 const size_t restrictedTech=resourceOffset+16*6*4+4+10*4+16*16*4+16*180*4+4+16*4;
 const size_t tableSize=(16+16*60)*4;
 auto restricted=body;
 for(int table=0;table<3;table++) {
     size_t at=restrictedTech+size_t(table)*tableSize;
     put(restricted,at,1);put(restricted,at+16*4,uint32_t(table==0?61:table==1?83:109));
     put(restricted,at+17*4,42);
 }
 check(s.load(pack(editor,restricted),&error),error.c_str());
 check(s.players[0].disabledTechnologies==std::vector<int>{61} &&
       s.players[0].disabledUnits==std::vector<int>({83,109}) && s.players[1].disabledUnits.empty(),
       "Use only the declared entries in each owner's technology, unit and building tables");
 // The expansion bulk-loads classic tables, then indexes them at its own 60-ID stride.
 auto classic=body;
 classic.erase(classic.begin()+restrictedTech,classic.begin()+restrictedTech+3*tableSize);
 std::vector<uint8_t> tables;
 for (int slots : {30,30,20}) {
     const size_t at=tables.size();
     tables.resize(at+(16+16*slots)*4,0xff);
     for (size_t owner=0;owner<16;++owner) put(tables,at+owner*4,owner==1?2:0);
     put(tables,at+(16+slots)*4,99); // Editor's second row.
     put(tables,at+(16+60)*4,slots==20?109:61);
 }
 classic.insert(classic.begin()+restrictedTech,tables.begin(),tables.end());
 const float oldVersion=1.22f;std::memcpy(classic.data()+4,&oldVersion,sizeof(oldVersion));
 check(s.load(pack(editor,classic),&error),error.c_str());
 check(s.players[1].disabledTechnologies==std::vector<int>({61,-1}) &&
       s.players[1].disabledUnits==std::vector<int>({61,109}),
       "Classic restriction counts select the runtime row, including a negative research ID");
 put(restricted,restrictedTech,61);
 check(!s.load(pack(editor,restricted),&error),"Reject a restriction count beyond the fixed-width table");
 const size_t typesOffset=resourceOffset-4-16,payloadOffset=typesOffset-16*12;
 for(size_t i=0;i<16*3;++i)check(word(body,payloadOffset+i*4)==0,"Original fixture has empty AI payloads");
 const std::string script="(defrule (true) => (disable-self))";
 auto custom=body;custom[typesOffset+1]=0;custom[typesOffset+2]=2;custom[typesOffset+3]=255;
 const size_t record=payloadOffset+12;put(custom,record,2);put(custom,record+4,3);put(custom,record+8,uint32_t(script.size()+1));
 std::vector<uint8_t> payload={'a',0,'c','t',0};payload.insert(payload.end(),script.begin(),script.end());payload.push_back(0);
 custom.insert(custom.begin()+record+12,payload.begin(),payload.end());
 check(s.load(pack(editor,custom),&error),error.c_str());
 check(s.players[1].aiSource==script&&s.players[1].aiName=="RandomGame"&&s.players[1].aiType==0,
     "Custom personality payload excludes legacy AI/city blobs and its terminating NUL");
 check(s.players[2].aiSource.empty()&&s.players[2].aiType==2&&s.players[3].aiType==255&&s.units.size()==5,
     "None and unknown AI type bytes remain distinct without changing later sections");
 // The original editor fixture ends with a v1.6 manager, zero triggers and two empty file flags.
 auto timed=body;
 check(s.triggerSystemVersion==1.6 && s.triggers.empty() && timed.size()>=21,"Empty v1.6 trigger fixture");
 const size_t countAt=timed.size()-12;
 put(timed,countAt,1);
 std::vector<uint8_t> header;
 auto field=[&](uint32_t value){size_t pos=header.size();header.resize(pos+4);put(header,pos,value);};
 field(2);header.push_back(0);field(70001);header.push_back(1);field(3);field(0xffffffffu);
 field(0);field(0);field(0);field(0);field(0); // Description, name, effects, conditions, editor index.
 timed.insert(timed.begin()+countAt+4,header.begin(),header.end());
 check(s.load(pack(editor,timed),&error) && s.triggers.size()==1,"Read a serialized v1.6 trigger record");
 const auto &trigger=s.triggers.front();
 check(!trigger.enabled && trigger.completed && trigger.objective && trigger.objectiveStringId==70001 &&
       trigger.objectiveOrder==3 && trigger.initialElapsed==-1,"Retain status, objective and signed elapsed as distinct fields");
 auto withFiles=body;
 check(word(withFiles,withFiles.size()-8)==0 && word(withFiles,withFiles.size()-4)==0,"Editor fixture has no included files");
 put(withFiles,withFiles.size()-8,1);
 auto appendWord=[&](uint32_t value){const size_t at=withFiles.size();withFiles.resize(at+4);put(withFiles,at,value);};
 appendWord(1);
 const std::string fileName="Mission-Population";
 for(const auto *value:{&fileName,&script}){
     appendWord(uint32_t(value->size()+1));withFiles.insert(withFiles.end(),value->begin(),value->end());withFiles.push_back(0);
 }
 check(s.load(pack(editor,withFiles),&error) && s.includedFiles.size()==1 &&
       s.includedFiles[0].first==fileName && s.includedFiles[0].second==script,"Scenario retains embedded personality includes");
 withFiles.pop_back();
 check(!s.load(pack(editor,withFiles),&error) && s.includedFiles.empty(),"Truncated included script clears partial scenario data");
 auto oversized=body;put(oversized,payloadOffset+8,0xffffffffu);
 check(!s.load(pack(editor,oversized),&error)&&s.players[0].aiName.empty(),"Oversized AI payload rejected and partial AI data cleared");
 auto varied=body;for(size_t p=0;p<16;++p)for(size_t r=0;r<6;++r)put(varied,resourceOffset+4*(p*6+r),uint32_t(p*100+r+1));
 check(s.load(pack(editor,varied),&error),error.c_str());for(size_t p=0;p<16;++p)for(size_t r=0;r<6;++r)check(s.players[p].resources[r]==(p<8&&r<5?0.f:float(p*100+r+1)),"Six-field alignment and later playable-player resource overrides");
 auto corrupt=body;put(corrupt,resourceOffset+16*6*4,0);check(!s.load(pack(editor,corrupt),&error)&&s.units.empty()&&s.map.tiles.empty(),"Bad victory separator is rejected and partial state cleared");
 auto truncated=editor;truncated.resize(16);check(!s.load(truncated,&error),"Truncated file rejected");
 check(s.load(read(argv[2]),&error),error.c_str());check(std::fabs(s.playerDataVersion-1.22f)<.0001f&&!s.map.tiles.empty()&&!s.units.empty(),"Older packaged 1.22 SCX still loads");
 for(int i=3;i<argc;++i)check(s.load(read(argv[i]),&error),error.c_str());
 std::cout<<"PASS: original SC1 units/resources, malformed input, older SCX and "<<argc-3<<" additional scenarios\n";
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
