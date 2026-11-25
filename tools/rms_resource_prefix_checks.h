// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "rms_stock_source.h"
// Original contiguous object rows after retained holocrons and forage.
static void rmsResourcePrefixChecks(swgb::Assets &assets) {
 const auto &data=assets.dat();
 struct Run {unsigned count;uint8_t terrain;};
 struct Point {float x,y,heading;unsigned facet;};
 const struct {uint32_t states[7];uint32_t eligibilityHash;swgb::RmsPlayerStart starts[2];std::vector<Run> terrain;std::vector<uint32_t> occupied;Point points[60];} cases[]={
{{1059630813u,3680253548u,3965563446u,735780137u,110738625u,1695897622u,1141006270u},2109666661u,{{72,14},{46,82}},{{1031,41},{3,9},{115,41},{7,9},{113,41},{7,9},{112,41},{9,9},{109,41},{4,9},{4,27},{3,9},{108,41},{5,9},{4,27},{3,9},{108,41},{5,9},{4,27},{3,9},{108,41},{5,9},{4,27},{3,9},{110,41},{11,9},{109,41},{11,9},{109,41},{3,9},{2,6},{5,9},{114,41},{2,6},{4,9},{303,41},{1,10},{118,41},{3,10},{116,41},{3,10},{118,41},{1,10},{119,41},{1,10},{6023,41},{5,9},{115,41},{2,9},{1,6},{5,9},{112,41},{1,9},{3,6},{4,9},{109,41},{5,9},{1,6},{6,9},{108,41},{12,9},{108,41},{12,9},{108,41},{12,9},{109,41},{11,9},{109,41},{12,9},{109,41},{11,9},{109,41},{11,9},{115,41},{2,9},{92,41},{1,10},{119,41},{3,10},{115,41},{3,10},{116,41},{3,10},{597,41},{1,10},{118,41},{3,10},{115,41},{4,10},{118,41},{1,10},{413,41},{1,10},{118,41},{4,10},{117,41},{4,10},{118,41},{1,10},{1725,41}},{905,1034,1266,1510,1511,1512,1513,1630,1631,1632,1633,1746,1750,1751,1752,1753,1870,1871,1872,1873,2660,2779,2780,2781,2898,2899,2900,3019,3139,5409,5791,5992,9043,9163,9644,9645,9646,9647,9764,9765,9766,9767,9880,9884,9885,9886,9887,10004,10005,10006,10007,10360,10582,10702,10703,10704,10820,10821,10822,10939,10940,10941,11539,11658,11659,11660,11776,11777,11778,11779,11898,12312,12431,12432,12433,12434,12552,12553,12554,12555,12674,12695,12986},{{82.5f,7.5f,0.0f,4},{82.5f,8.5f,0.0f,5},{83.5f,8.5f,0.0f,3},{83.5f,7.5f,0.0f,3},{81.5f,7.5f,0.0f,5},{81.5f,8.5f,0.0f,5},{35.5f,89.5f,0.0f,4},{35.5f,88.5f,0.0f,0},{36.5f,89.5f,0.0f,3},{36.5f,88.5f,0.0f,2},{35.5f,90.5f,0.0f,0},{35.5f,91.5f,0.0f,5},{62.5f,27.5f,0.6283185482025146f,0},{62.5f,28.5f,3.1415927410125732f,4},{61.5f,28.5f,0.0f,9},{61.5f,27.5f,0.0f,9},{61.5f,29.5f,0.6283185482025146f,0},{60.5f,29.5f,0.0f,9},{61.5f,30.5f,1.884955644607544f,2},{45.5f,68.5f,4.398229598999023f,6},{45.5f,67.5f,1.2566370964050293f,1},{46.5f,67.5f,5.654866695404053f,8},{46.5f,66.5f,4.398229598999023f,6},{46.5f,65.5f,1.2566370964050293f,1},{45.5f,65.5f,5.026548385620117f,7},{45.5f,66.5f,1.884955644607544f,2},{49.5f,20.5f,1.2566370964050293f,1},{50.5f,20.5f,5.654866695404053f,8},{50.5f,19.5f,0.0f,9},{49.5f,19.5f,3.1415927410125732f,4},{26.5f,95.5f,3.1415927410125732f,4},{27.5f,95.5f,5.026548385620117f,7},{26.5f,94.5f,4.398229598999023f,6},{26.5f,93.5f,1.2566370964050293f,1},{102.5f,19.5f,3.769911289215088f,5},{103.5f,19.5f,3.769911289215088f,5},{103.5f,20.5f,1.2566370964050293f,1},{103.5f,21.5f,1.884955644607544f,2},{21.5f,50.5f,0.6283185482025146f,0},{22.5f,50.5f,1.884955644607544f,2},{22.5f,51.5f,3.1415927410125732f,4},{22.5f,52.5f,1.884955644607544f,2},{86.5f,23.5f,1.2566370964050293f,1},{85.5f,23.5f,0.0f,9},{84.5f,23.5f,0.6283185482025146f,0},{85.5f,22.5f,4.398229598999023f,6},{85.5f,21.5f,0.6283185482025146f,0},{61.5f,68.5f,4.398229598999023f,6},{62.5f,68.5f,4.398229598999023f,6},{62.5f,67.5f,5.026548385620117f,7},{60.5f,68.5f,4.398229598999023f,6},{62.5f,66.5f,3.1415927410125732f,4},{47.5f,32.5f,3.769911289215088f,5},{47.5f,31.5f,3.1415927410125732f,4},{48.5f,31.5f,3.769911289215088f,5},{47.5f,30.5f,4.398229598999023f,6},{30.5f,103.5f,2.5132741928100586f,3},{31.5f,103.5f,3.769911289215088f,5},{30.5f,102.5f,5.026548385620117f,7},{30.5f,101.5f,5.654866695404053f,8}}},
{{2044797045u,575624510u,684397231u,3424607145u,1140222785u,1372932246u,172357129u},852058587u,{{14,77},{82,41}},{{4398,41},{4,9},{115,41},{9,9},{111,41},{12,9},{109,41},{11,9},{109,41},{11,9},{108,41},{11,9},{109,41},{6,9},{1,6},{4,9},{109,41},{5,9},{3,6},{3,9},{109,41},{6,9},{1,6},{4,9},{110,41},{10,9},{110,41},{7,9},{114,41},{6,9},{61,41},{1,10},{55,41},{3,9},{61,41},{3,10},{116,41},{5,10},{118,41},{1,10},{307,41},{1,10},{118,41},{3,10},{117,41},{2,10},{118,41},{2,10},{119,41},{1,10},{1290,41},{2,10},{117,41},{2,10},{116,41},{4,10},{66,41},{2,9},{50,41},{1,10},{66,41},{4,9},{112,41},{9,9},{111,41},{10,9},{110,41},{3,9},{4,27},{3,9},{110,41},{3,9},{4,27},{3,9},{61,41},{2,10},{47,41},{3,9},{4,27},{5,9},{58,41},{3,10},{46,41},{4,9},{4,27},{5,9},{60,41},{1,10},{46,41},{13,9},{59,41},{3,10},{45,41},{11,9},{62,41},{1,10},{48,41},{9,9},{113,41},{7,9},{114,41},{5,9},{4422,41}},{3644,4093,4281,4286,4636,4760,4761,4762,4763,4880,4881,4882,4883,5000,5001,5002,5003,5115,5120,5121,5122,5123,5786,5906,5907,5908,6025,6026,6027,6028,6029,6148,6456,6575,6576,6577,6695,6696,6815,6816,6936,7016,8227,8228,8285,8346,8347,8464,8465,8466,8467,8534,8586,8748,8768,9012,9013,9014,9015,9132,9133,9134,9135,9200,9201,9252,9253,9254,9255,9319,9320,9321,9372,9373,9374,9375,9441,9560,9561,9562,9681,9728,11127},{{21.5f,66.5f,0.0f,1},{22.5f,66.5f,0.0f,5},{23.5f,66.5f,0.0f,3},{22.5f,67.5f,0.0f,4},{23.5f,67.5f,0.0f,3},{23.5f,68.5f,0.0f,3},{73.5f,51.5f,0.0f,2},{72.5f,51.5f,0.0f,4},{72.5f,52.5f,0.0f,0},{72.5f,50.5f,0.0f,0},{72.5f,49.5f,0.0f,1},{71.5f,49.5f,0.0f,4},{26.5f,90.5f,5.654866695404053f,8},{27.5f,90.5f,3.1415927410125732f,4},{27.5f,89.5f,1.884955644607544f,2},{27.5f,88.5f,0.0f,9},{28.5f,90.5f,3.769911289215088f,5},{27.5f,91.5f,0.6283185482025146f,0},{27.5f,92.5f,2.5132741928100586f,3},{67.5f,27.5f,1.2566370964050293f,1},{67.5f,26.5f,0.0f,9},{66.5f,26.5f,0.0f,9},{68.5f,26.5f,3.1415927410125732f,4},{69.5f,26.5f,4.398229598999023f,6},{69.5f,25.5f,1.2566370964050293f,1},{69.5f,24.5f,3.769911289215088f,5},{26.5f,101.5f,5.654866695404053f,8},{27.5f,101.5f,3.769911289215088f,5},{27.5f,102.5f,1.884955644607544f,2},{25.5f,101.5f,0.0f,9},{58.5f,22.5f,0.6283185482025146f,0},{57.5f,22.5f,5.654866695404053f,8},{56.5f,22.5f,5.026548385620117f,7},{59.5f,22.5f,0.0f,9},{37.5f,50.5f,2.5132741928100586f,3},{38.5f,50.5f,5.026548385620117f,7},{38.5f,51.5f,5.026548385620117f,7},{39.5f,51.5f,1.2566370964050293f,1},{89.5f,9.5f,5.026548385620117f,7},{88.5f,9.5f,3.1415927410125732f,4},{87.5f,9.5f,4.398229598999023f,6},{87.5f,8.5f,0.0f,9},{18.5f,92.5f,3.1415927410125732f,4},{18.5f,93.5f,1.2566370964050293f,1},{18.5f,94.5f,1.884955644607544f,2},{17.5f,92.5f,5.026548385620117f,7},{16.5f,92.5f,1.2566370964050293f,1},{66.5f,49.5f,1.2566370964050293f,1},{66.5f,48.5f,0.0f,9},{66.5f,47.5f,5.026548385620117f,7},{66.5f,50.5f,3.1415927410125732f,4},{67.5f,49.5f,1.2566370964050293f,1},{18.5f,57.5f,1.884955644607544f,2},{18.5f,58.5f,5.026548385620117f,7},{17.5f,58.5f,3.1415927410125732f,4},{17.5f,57.5f,4.398229598999023f,6},{57.5f,59.5f,5.026548385620117f,7},{58.5f,59.5f,4.398229598999023f,6},{58.5f,60.5f,1.884955644607544f,2},{58.5f,58.5f,0.0f,9}}},
{{3390642250u,923146951u,390800235u,3754702277u,2600183773u,3452670155u,2746381968u},3089426972u,{{72,14},{46,82}},{{1510,0},{4,27},{116,0},{4,27},{116,0},{4,27},{116,0},{4,27},{12526,0}},{1031,1506,1510,1511,1512,1513,1625,1630,1631,1632,1633,1750,1751,1752,1753,1870,1871,1872,1873,1986,6041,8168,9053,9160,9168,9280,9644,9645,9646,9647,9764,9765,9766,9767,9884,9885,9886,9887,10004,10005,10006,10007,11043,11476,14140},{{75.5f,2.5f,0.0f,4},{75.5f,1.5f,0.0f,0},{75.5f,3.5f,0.0f,3},{76.5f,1.5f,0.0f,3},{74.5f,3.5f,0.0f,1},{74.5f,4.5f,0.0f,5},{46.5f,92.5f,0.0f,1},{47.5f,92.5f,0.0f,4},{47.5f,91.5f,0.0f,2},{46.5f,93.5f,0.0f,4},{47.5f,93.5f,0.0f,0},{45.5f,93.5f,0.0f,3},{63.5f,26.5f,2.5132741928100586f,3},{63.5f,25.5f,2.5132741928100586f,3},{64.5f,25.5f,1.2566370964050293f,1},{64.5f,24.5f,2.5132741928100586f,3},{65.5f,24.5f,5.654866695404053f,8},{64.5f,23.5f,4.398229598999023f,6},{63.5f,23.5f,5.654866695404053f,8},{53.5f,96.5f,1.2566370964050293f,1},{53.5f,95.5f,3.769911289215088f,5},{54.5f,95.5f,5.026548385620117f,7},{54.5f,96.5f,3.769911289215088f,5},{55.5f,96.5f,3.769911289215088f,5},{55.5f,97.5f,1.2566370964050293f,1},{54.5f,97.5f,1.884955644607544f,2},{81.5f,35.5f,0.0f,9},{81.5f,34.5f,3.769911289215088f,5},{80.5f,34.5f,5.026548385620117f,7},{81.5f,36.5f,4.398229598999023f,6},{39.5f,100.5f,2.5132741928100586f,3},{38.5f,100.5f,5.026548385620117f,7},{40.5f,100.5f,5.026548385620117f,7},{38.5f,99.5f,0.6283185482025146f,0},{42.5f,29.5f,3.1415927410125732f,4},{43.5f,29.5f,3.769911289215088f,5},{43.5f,30.5f,2.5132741928100586f,3},{43.5f,31.5f,4.398229598999023f,6},{76.5f,57.5f,1.2566370964050293f,1},{76.5f,58.5f,1.884955644607544f,2},{77.5f,58.5f,5.026548385620117f,7},{77.5f,59.5f,4.398229598999023f,6},{88.5f,13.5f,5.654866695404053f,8},{88.5f,12.5f,2.5132741928100586f,3},{88.5f,11.5f,5.654866695404053f,8},{87.5f,12.5f,5.026548385620117f,7},{87.5f,11.5f,3.769911289215088f,5},{28.5f,67.5f,2.5132741928100586f,3},{28.5f,68.5f,2.5132741928100586f,3},{29.5f,67.5f,3.769911289215088f,5},{29.5f,66.5f,3.1415927410125732f,4},{29.5f,65.5f,1.884955644607544f,2},{89.5f,37.5f,3.1415927410125732f,4},{88.5f,37.5f,5.026548385620117f,7},{87.5f,37.5f,0.6283185482025146f,0},{87.5f,38.5f,3.1415927410125732f,4},{26.5f,84.5f,5.654866695404053f,8},{26.5f,85.5f,0.0f,9},{25.5f,85.5f,0.6283185482025146f,0},{24.5f,85.5f,1.884955644607544f,2}}},
{{2392117237u,44354340u,229882520u,3943350083u,93237432u,4168426360u,698240864u},438637175u,{{14,77},{82,41}},{{9012,0},{4,27},{116,0},{4,27},{116,0},{4,27},{116,0},{4,27},{5024,0}},{698,2085,4167,4276,4278,4279,4760,4761,4762,4763,4880,4881,4882,4883,5000,5001,5002,5003,5120,5121,5122,5123,8110,8410,8535,9012,9013,9014,9015,9132,9133,9134,9135,9252,9253,9254,9255,9372,9373,9374,9375,9608,9728,13137,13167},{{9.5f,67.5f,0.0f,5},{10.5f,67.5f,0.0f,5},{10.5f,66.5f,0.0f,1},{11.5f,66.5f,0.0f,1},{10.5f,65.5f,0.0f,5},{12.5f,66.5f,0.0f,3},{71.5f,49.5f,0.0f,4},{71.5f,48.5f,0.0f,4},{72.5f,48.5f,0.0f,5},{72.5f,49.5f,0.0f,1},{72.5f,50.5f,0.0f,4},{71.5f,50.5f,0.0f,4},{27.5f,86.5f,1.884955644607544f,2},{27.5f,85.5f,1.884955644607544f,2},{28.5f,86.5f,0.0f,9},{29.5f,86.5f,5.654866695404053f,8},{30.5f,86.5f,1.2566370964050293f,1},{30.5f,87.5f,4.398229598999023f,6},{27.5f,87.5f,5.654866695404053f,8},{80.5f,27.5f,1.2566370964050293f,1},{80.5f,26.5f,2.5132741928100586f,3},{79.5f,26.5f,5.654866695404053f,8},{81.5f,27.5f,3.1415927410125732f,4},{81.5f,26.5f,0.6283185482025146f,0},{81.5f,28.5f,5.654866695404053f,8},{80.5f,28.5f,4.398229598999023f,6},{27.5f,99.5f,0.0f,9},{27.5f,98.5f,1.884955644607544f,2},{27.5f,100.5f,5.026548385620117f,7},{26.5f,100.5f,0.6283185482025146f,0},{100.5f,18.5f,5.026548385620117f,7},{100.5f,19.5f,5.654866695404053f,8},{101.5f,19.5f,5.654866695404053f,8},{101.5f,18.5f,5.026548385620117f,7},{44.5f,84.5f,1.884955644607544f,2},{44.5f,83.5f,5.026548385620117f,7},{43.5f,83.5f,4.398229598999023f,6},{42.5f,83.5f,5.026548385620117f,7},{97.5f,72.5f,2.5132741928100586f,3},{96.5f,72.5f,0.6283185482025146f,0},{95.5f,72.5f,1.884955644607544f,2},{94.5f,72.5f,4.398229598999023f,6},{5.5f,91.5f,1.2566370964050293f,1},{6.5f,91.5f,1.884955644607544f,2},{6.5f,92.5f,2.5132741928100586f,3},{7.5f,91.5f,0.6283185482025146f,0},{4.5f,91.5f,4.398229598999023f,6},{64.5f,57.5f,1.2566370964050293f,1},{63.5f,57.5f,5.026548385620117f,7},{64.5f,56.5f,1.884955644607544f,2},{65.5f,56.5f,0.6283185482025146f,0},{65.5f,55.5f,5.654866695404053f,8},{35.5f,73.5f,1.2566370964050293f,1},{34.5f,73.5f,2.5132741928100586f,3},{34.5f,74.5f,1.2566370964050293f,1},{35.5f,74.5f,4.398229598999023f,6},{103.5f,57.5f,1.884955644607544f,2},{104.5f,57.5f,0.0f,9},{104.5f,56.5f,3.1415927410125732f,4},{105.5f,57.5f,4.398229598999023f,6}}},
};
 size_t caseIndex=0;bool defaultOreRadiusChangesRng=false;
 for(const auto &c:cases) {
  std::vector<uint8_t> terrain;for(auto run:c.terrain)terrain.insert(terrain.end(),run.count,run.terrain);
  std::vector<swgb::RmsPlayerStart> starts(c.starts,c.starts+2);auto occupied=c.occupied;
  uint32_t rng=c.states[0];size_t index=0;
  std::vector<uint8_t> eligibility;
  for(int row=0;row<6;++row) {
   const int counts[]={6,7,4,4,5,4};
   const auto distance=row==2?swgb::RmsResourceDistance::Medium:(row==3 || row==5)?swgb::RmsResourceDistance::Far:swgb::RmsResourceDistance::Near;
   swgb::RmsResourceGroups group{2,1,uint32_t(counts[row]),0,row>=4?2u:3u};
   std::vector<swgb::RmsTimberPlacement> out;std::string error;
   check(swgb::generateRmsGroupedResourcePlacements(120,120,terrain,data,row>=4?102:row==0?59:66,group,rng,out,&error,occupied,16000000,starts,distance,&eligibility),error.c_str());
   check(rng==c.states[row+1] && out.size()==size_t(counts[row]*2),"resource prefix row RNG/count");
   for(auto &o:out) {
    const auto &expected=c.points[index++];
    check(o.x==expected.x && o.y==expected.y && o.facet==expected.facet && o.headingRadians==expected.heading,"resource prefix coordinate/facet/heading");
    occupied.push_back(uint32_t(o.y)*120+uint32_t(o.x));
   }
  }
  uint32_t hash=2166136261u;for(auto v:eligibility)hash=(hash^v)*16777619u;
  check(hash==c.eligibilityHash,"original complete persistent eligibility raster");
  const bool forest=caseIndex<2;
  const uint32_t seed=(caseIndex++%2)?12345u:1u;
  for(int row=0;row<6;++row) {
    const int counts[]={6,7,4,4,5,4};
    const auto source=rmsStockResourceSource(forest,row+1);
    swgb::RmsScript script;std::string error;
    check(script.load(0,[&](int32_t id,std::vector<uint8_t> &bytes){if(id)return false;bytes.assign(source.begin(),source.end());return true;},{},&error),error.c_str());
    uint32_t state=seed;swgb::RmsMap map;
    check(swgb::generateRmsMap(script,{},120,120,data,state,map,&error,2,{1,1}),error.c_str());
    uint32_t final=c.states[row+1]*214013u+2531011u;
    size_t count=0;for(int j=0;j<=row;++j)count+=counts[j]*2;
    check(state==final && map.terrain==terrain && map.resourcesAfterOwned.size()==count+5 && map.ownedObjects.size()==10,
          "original full RMS resource-prefix terrain/count/RNG");
    if(row==5) {
      swgb::Game game(assets);state=seed;
      check(game.initRms(script,{},120,state,&error,2,{1,1}),error.c_str());
      check(state==final && game.activeObjectCount()==map.scenery.size()+75,"complete resource prefix native import count/RNG");
      for(size_t j=0;j<map.resourcesAfterOwned.size();++j) {
        const auto id=uint32_t(map.scenery.size()+11+j);const auto position=game.objectPosition(id);
        const auto &expected=map.resourcesAfterOwned[j];
        check(game.objectUnitId(id)==expected.unitId && game.objectPlayer(id)==0 && position[0]==expected.y && position[1]==120-expected.x,
              "resource prefix preserves native IDs, ownership and coordinates");
        if(expected.unitId==285) {
          check(expected.actorClockSeed.has_value(),"RMS retains the holocron constructor seed");
          uint32_t clockSeed=*expected.actorClockSeed;
          const uint32_t offset=swgb::genieRandomDraw(clockSeed)%500;
          swgb::genieRandomDraw(clockSeed);
          const uint32_t secondary=750+swgb::genieRandomDraw(clockSeed)%500;
          const uint32_t threshold=3750+swgb::genieRandomDraw(clockSeed)%2500;
          check(game.idleRandomFieldsForTesting(id)==std::array<uint32_t,3>{offset,secondary,threshold},
                "RMS holocrons retain their individual search intervals");
        }
      }
      auto defaultSource=source;defaultSource.erase(defaultSource.rfind("group_placement_radius 2"),23);
      auto explicitSource=source;explicitSource.replace(explicitSource.rfind("group_placement_radius 2"),23,"group_placement_radius 3");
      swgb::RmsScript defaultScript,explicitScript;
      const auto load=[&](const std::string &text,swgb::RmsScript &target) {
        return target.load(0,[&](int32_t id,std::vector<uint8_t> &bytes){if(id)return false;bytes.assign(text.begin(),text.end());return true;},{},&error);
      };
      check(load(defaultSource,defaultScript) && load(explicitSource,explicitScript),error.c_str());
      uint32_t defaultState=seed,explicitState=seed;swgb::RmsMap defaultMap,explicitMap;
      check(swgb::generateRmsMap(defaultScript,{},120,120,data,defaultState,defaultMap,&error,2,{1,1}),error.c_str());
      check(swgb::generateRmsMap(explicitScript,{},120,120,data,explicitState,explicitMap,&error,2,{1,1}),error.c_str());
      // General object rows now support radius3. This checks parser defaults
      // and controller consistency; original radius2 goldens remain unchanged.
      check(defaultState==explicitState && defaultMap.terrain==explicitMap.terrain &&
            defaultMap.resourcesAfterOwned.size()==explicitMap.resourcesAfterOwned.size(),
            "Omitted ore radius uses supported explicit radius3 semantics");
      for(size_t i=0;i<defaultMap.resourcesAfterOwned.size();++i) {
        const auto &a=defaultMap.resourcesAfterOwned[i],&b=explicitMap.resourcesAfterOwned[i];
        check(a.unitId==b.unitId && a.x==b.x && a.y==b.y && a.facet==b.facet && a.headingRadians==b.headingRadians,
              "Default and explicit radius3 preserve identical resource appearances and positions");
      }
      defaultOreRadiusChangesRng|=defaultState!=final;
    }
    for(size_t j=0;j<count;++j) {
      const auto &actual=map.resourcesAfterOwned[j+5];const auto &expected=c.points[j];
      check(actual.x==expected.x && actual.y==expected.y && actual.facet==expected.facet && actual.headingRadians==expected.heading,
            "original full RMS resource-prefix position/appearance");
    }
  }
  auto retained=eligibility;auto before=rng;std::vector<swgb::RmsTimberPlacement> out;std::string error;
  swgb::RmsResourceGroups group{2,1,4,0,3};
  check(!swgb::generateRmsGroupedResourcePlacements(120,120,terrain,data,66,group,rng,out,&error,occupied,1,starts,swgb::RmsResourceDistance::Medium,&eligibility),"resource work budget rejected");
  check(rng==before && out.empty() && eligibility==retained,"resource failure preserves persistent eligibility and RNG");
  check(!swgb::generateRmsGroupedResourcePlacements(120,120,terrain,data,66,group,rng,out,&error,occupied,16000000,starts,swgb::RmsResourceDistance::Near,&eligibility),"ambiguous four-object near Nova rejected");
  group.radius=2;
  check(!swgb::generateRmsGroupedResourcePlacements(120,120,terrain,data,102,group,rng,out,&error,occupied,16000000,starts,swgb::RmsResourceDistance::Medium,&eligibility),"unproven medium ore rejected");
 }
 check(defaultOreRadiusChangesRng,"Supported default ore radius3 is not silently treated as radius2");
 std::puts("PASS: original near/medium/far Nova and near/far ore after retained resources");
}
