// Pieces of the drawing for the exports, many under way at once: each is painted just as ds_region() does, but the chip gets a row of them and the
// app waits once instead of after every one. A piece that got lost says so when it is fetched, and is then painted again by ds_region().
struct Going{id<MTLCommandBuffer>c;id<MTLBuffer>b;int w,h;};
static std::map<int32_t,Going>going;static int32_t goingN;static size_t goingPx; // goingPx: pixels in the buffer at hand
/// What strokes look like lies in memory both sides see: nothing may change there while a piece still has to be painted.
static void landAll(){if(going.empty())return;id<MTLCommandBuffer>c=going.rbegin()->second.c;if(CB==c){send(nil);goingPx=0;}[c waitUntilCompleted];asSlow(c);}
