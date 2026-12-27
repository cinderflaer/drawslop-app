// Runs on the Mac while building: writes every shader of native/shaders.hlsl.h as its own HLSL file, for shaders.sh to turn into GLSL.
#include <cstdio>
#include <string>
#include <regex>
#include "../shaders.hlsl.h"
static std::string dir;
/// The tables of strokes become a texture: many tablets can't read a buffer in a vertex shader.
static std::string fit(std::string s){auto rep=[&](const std::string&a,const std::string&b){for(size_t i=0;(i=s.find(a,i))!=std::string::npos;i+=b.size())s.replace(i,a.size(),b);};
 rep("StructuredBuffer<Shape> shapes:register(t0);","Texture2D shapesT:register(t0);\nShape shapeAt(uint i){int x=int(i%256u)*4,y=int(i/256u);float4 p=shapesT.Load(int3(x+2,y,0)),q=shapesT.Load(int3(x+3,y,0));Shape s;s.c0=shapesT.Load(int3(x,y,0));s.c1=shapesT.Load(int3(x+1,y,0));s.mat=p.x;s.scale=p.y;s.amount=p.z;s.angle=p.w;s.soft=q.x;s.rough=q.y;s.follow=q.z;s.seed=q.w;return s;}");
 s=std::regex_replace(s,std::regex("shapes\\[([^\\]]*)\\]"),"shapeAt($1)");
 rep("Texture2DArray grains","Texture2D grains");rep("float3(gp*.008,s.seed*0)","gp*.008");return s;}
static void out(const char*name,const char*entry,const char*stage,const std::string&s){std::string f=dir+"/"+name+"."+entry+"."+stage+".hlsl";FILE*h=fopen(f.c_str(),"w");std::string t=fit(s);fwrite(t.data(),1,t.size(),h);fclose(h);}
int main(int,char**v){dir=v[1];std::string cm=HLSL_COMMON,mn=cm+HLSL_CUSTOM_DEFAULT+HLSL_MAIN,cp=cm+HLSL_BLEND+HLSL_COMP,s=cm+HLSL_BLEND+HLSL_DAB;
 for(auto e:{"vs","vsfan"})out("x",e,"vert",mn);for(auto e:{"ps","psnull"})out("x",e,"frag",mn);
 for(auto e:{"vsq","vsui"})out("x",e,"vert",cp);for(auto e:{"pscomp","psart","psrim","pscopy","psui","psthumb","pswarp","psphoto","pssheet","psburn","psload"})out("x",e,"frag",cp);
 for(auto e:{"vsdab","vscov","vsmix"})out("x",e,"vert",s);
 for(int i=0;i<2;i++)for(auto e:{"psdab","pscov","pscovb","psmix"})out(i?"1":"0",e,"frag",std::string("#define ISPS ")+(i?"true\n":"false\n")+s);
 // The same as in dabSetup() of host_win.cpp, whose own text never gets here: a tablet may cut half numbers off, and smudged paint would lose its colour.
 static const char NEAREST[]="uint4 nearest16(float4 c){uint4 h=f32tof16(c);float4 a=c-f16tof32(h),b=f16tof32(h+1)-c;return h+uint4(a>b||(a==b&&(h&1)!=0));}\n#define f32tof16 nearest16\n";
 std::string c=std::string("#define CS\n#define ATW(p,v) atl[p]=v\n")+NEAREST+HLSL_COMMON+HLSL_BLEND+HLSL_SPEC+"[[vk::image_format(\"rgba8\")]] RWTexture2D<float4> atl:register(u0);RWStructuredBuffer<uint2> cv:register(u1);RWStructuredBuffer<uint2> under:register(u2);RWStructuredBuffer<uint> seen:register(u3);RWStructuredBuffer<float4> fa:register(u4);RWStructuredBuffer<float4> fb:register(u5);cbuffer SB:register(b2){float4 sA,sB,sC,sD,sE;};\n"+HLSL_DAB+HLSL_MIX+"[numthreads(8,8,1)]void csbegin(uint3 d:SV_DispatchThreadID){begincell(d.xy);}\n[numthreads(8,8,1)]void csmix(uint3 d:SV_DispatchThreadID){mixcell(d.xy);}\n";
 out("x","csbegin","comp",c);for(int i=0;i<2;i++)out(i?"1":"0","csmix","comp",std::string("#define ISPS ")+(i?"true\n":"false\n")+c);}
