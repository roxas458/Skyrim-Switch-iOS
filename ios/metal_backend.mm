#import "metal_backend.hpp"
#import <Metal/Metal.h>
#import <CoreGraphics/CoreGraphics.h>
#include "port/graphics.hpp"
#include <array>
#include <vector>
#include <cstring>

namespace {
using namespace port::graphics;
NSString *errorText(NSError *error, NSString *fallback) {
    return error.localizedDescription ?: fallback;
}
// This backend intentionally supports a single synthetic RGBA8 render target.
// All commands must pass the portable graphics validator first.
bool render(id<MTLDevice> gpu, const Device& model, const CommandList& list,
            port::graphics::Handle target, std::vector<std::uint8_t>& pixels, NSString **diagnostic) {
    Queue validator;
    auto submission=validator.submit(model,list);
    const auto* surface=model.get(target);
    if(submission.status!=Status::success || submission.passes!=1 ||
       !surface || surface->kind!=Kind::texture) {
        *diagnostic=@"Invalid graphics submission";return false;
    }
    id<MTLCommandQueue> queue=[gpu newCommandQueue];
    MTLTextureDescriptor *desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
        width:surface->width height:surface->height mipmapped:NO];
    desc.storageMode=MTLStorageModePrivate;
    desc.usage=MTLTextureUsageRenderTarget;
    id<MTLTexture> texture=[gpu newTextureWithDescriptor:desc];
    if(!queue || !texture) {*diagnostic=@"Metal resource allocation failed";return false;}
    NSString *source=@"#include <metal_stdlib>\n"
        @"using namespace metal;\n"
        @"vertex float4 fixture_vertex(uint vid [[vertex_id]], const device uchar* bytes [[buffer(0)]], constant uint& stride [[buffer(1)]]) {\n"
        @"  const device float* p = reinterpret_cast<const device float*>(bytes + vid * stride);\n"
        @"  return float4(p[0], p[1], 0.0, 1.0);\n"
        @"}\n"
        @"fragment float4 fixture_fragment() { return float4(1.0, 0.0, 0.0, 1.0); }\n";
    NSError *error=nil;
    id<MTLLibrary> library=[gpu newLibraryWithSource:source options:nil error:&error];
    if(!library){*diagnostic=errorText(error,@"Metal shader compilation failed");return false;}
    MTLRenderPipelineDescriptor *pipelineDesc=[MTLRenderPipelineDescriptor new];
    pipelineDesc.vertexFunction=[library newFunctionWithName:@"fixture_vertex"];
    pipelineDesc.fragmentFunction=[library newFunctionWithName:@"fixture_fragment"];
    pipelineDesc.colorAttachments[0].pixelFormat=MTLPixelFormatRGBA8Unorm;
    id<MTLRenderPipelineState> pipeline=[gpu newRenderPipelineStateWithDescriptor:pipelineDesc error:&error];
    if(!pipeline){*diagnostic=errorText(error,@"Metal pipeline creation failed");return false;}
    id<MTLCommandBuffer> batch=[queue commandBuffer];
    if(!batch){*diagnostic=@"Metal command buffer unavailable";return false;}
    id<MTLRenderCommandEncoder> encoder=nil;
    for(const auto& command:list.commands()) {
        switch(command.op) {
        case Op::beginPass:{
            if(command.resource!=target){*diagnostic=@"Unsupported render target";return false;}
            MTLRenderPassDescriptor *pass=[MTLRenderPassDescriptor renderPassDescriptor];
            auto attachment=pass.colorAttachments[0];
            attachment.texture=texture;
            attachment.loadAction=MTLLoadActionClear;
            attachment.storeAction=MTLStoreActionStore;
            attachment.clearColor=MTLClearColorMake(command.clear[0],command.clear[1],command.clear[2],command.clear[3]);
            encoder=[batch renderCommandEncoderWithDescriptor:pass];
            if(!encoder){*diagnostic=@"Metal render encoder unavailable";return false;}
            [encoder setRenderPipelineState:pipeline];
            break;
        }
        case Op::drawTriangles:{
            const auto* buffer=model.get(command.resource);
            id<MTLBuffer> vertices=[gpu newBufferWithBytes:buffer->bytes.data() length:buffer->bytes.size() options:MTLResourceStorageModeShared];
            if(!vertices){[encoder endEncoding];*diagnostic=@"Metal vertex allocation failed";return false;}
            std::uint32_t stride=command.stride;
            [encoder setVertexBuffer:vertices offset:0 atIndex:0];
            [encoder setVertexBytes:&stride length:sizeof(stride) atIndex:1];
            [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:command.firstVertex vertexCount:command.vertexCount];
            break;
        }
        case Op::endPass:[encoder endEncoding];encoder=nil;break;
        }
    }
    const NSUInteger rowBytes=(static_cast<NSUInteger>(surface->width)*4+255)&~NSUInteger(255);
    const NSUInteger size=rowBytes*surface->height;
    id<MTLBuffer> readback=[gpu newBufferWithLength:size options:MTLResourceStorageModeShared];
    id<MTLBlitCommandEncoder> blit=[batch blitCommandEncoder];
    if(!readback||!blit){if(blit)[blit endEncoding];*diagnostic=@"Metal readback allocation failed";return false;}
    [blit copyFromTexture:texture sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0)
        sourceSize:MTLSizeMake(surface->width,surface->height,1) toBuffer:readback destinationOffset:0
        destinationBytesPerRow:rowBytes destinationBytesPerImage:size];
    [blit endEncoding];
    [batch commit];
    [batch waitUntilCompleted];
    if(batch.status!=MTLCommandBufferStatusCompleted){*diagnostic=errorText(batch.error,@"GPU command failed");return false;}
    pixels.resize(static_cast<std::size_t>(surface->width)*surface->height*4);
    for(std::size_t y=0;y<surface->height;++y)
        std::memcpy(pixels.data()+y*surface->width*4,static_cast<const std::uint8_t*>(readback.contents)+y*rowBytes,surface->width*4);
    return true;
}
}
UIImage *RunMetalFixture(NSString **diagnostic) {
    @autoreleasepool {
        try {
            id<MTLDevice> gpu=MTLCreateSystemDefaultDevice();
            if(!gpu){*diagnostic=@"Metal device unavailable";return nil;}
            Device model;port::graphics::Handle target=0,vertices=0;
            constexpr std::uint32_t w=64,h=64;
            const std::array<float,6> triangle{-0.5f,-0.5f,0.5f,-0.5f,0.0f,0.5f};
            CommandList list;
            if(model.createTexture(w,h,target)!=Status::success ||
               model.createBuffer(sizeof(triangle),vertices)!=Status::success ||
               model.upload(vertices,0,reinterpret_cast<const std::uint8_t*>(triangle.data()),sizeof(triangle))!=Status::success ||
               list.begin(target,{0,0,1,1})!=Status::success ||
               list.draw(vertices,0,3)!=Status::success || list.end()!=Status::success) {
                *diagnostic=@"Synthetic graphics fixture setup failed";return nil;
            }
            std::vector<std::uint8_t> pixels;
            if(!render(gpu,model,list,target,pixels,diagnostic))return nil;
            auto at=[&](unsigned x,unsigned y){return pixels.data()+(y*w+x)*4;};
            const auto* center=at(32,32);const auto* corner=at(0,0);
            auto red=[](const std::uint8_t* p){return p[0]>250&&p[1]<5&&p[2]<5&&p[3]>250;};
            auto blue=[](const std::uint8_t* p){return p[0]<5&&p[1]<5&&p[2]>250&&p[3]>250;};
            std::size_t redCount=0,blueCount=0;
            for(std::size_t i=0;i<pixels.size();i+=4){if(red(&pixels[i]))++redCount;if(blue(&pixels[i]))++blueCount;}
            if(!red(center)||!blue(corner)||redCount<450||redCount>580||redCount+blueCount!=w*h) {
                *diagnostic=@"GPU pixel verification failed";return nil;
            }
            NSData *data=[NSData dataWithBytes:pixels.data() length:pixels.size()];
            CGDataProviderRef provider=CGDataProviderCreateWithCFData((__bridge CFDataRef)data);
            CGColorSpaceRef color=CGColorSpaceCreateDeviceRGB();
            CGImageRef image=(provider&&color)?CGImageCreate(w,h,8,32,w*4,color,
                static_cast<CGBitmapInfo>(kCGImageAlphaLast|kCGBitmapByteOrder32Big),provider,nullptr,false,kCGRenderingIntentDefault):nullptr;
            UIImage *result=image?[UIImage imageWithCGImage:image]:nil;
            if(image)CGImageRelease(image);if(color)CGColorSpaceRelease(color);if(provider)CGDataProviderRelease(provider);
            *diagnostic=result?[NSString stringWithFormat:@"Metal GPU: PASS\n%@\n%lu triangle pixels",gpu.name,(unsigned long)redCount]:@"Readback image creation failed";
            return result;
        } catch(...) {*diagnostic=@"Metal fixture failed";return nil;}
    }
}
