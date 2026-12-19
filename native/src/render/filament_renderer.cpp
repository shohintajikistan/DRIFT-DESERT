#include "shohin/filament_renderer.hpp"
#include <filament/Camera.h>
#include <filament/Engine.h>
#include <filament/IndexBuffer.h>
#include <filament/Material.h>
#include <filament/MaterialInstance.h>
#include <filament/RenderableManager.h>
#include <filament/Renderer.h>
#include <filament/Scene.h>
#include <filament/Skybox.h>
#include <filament/Options.h>
#include <filament/SwapChain.h>
#include <filament/VertexBuffer.h>
#include <filament/View.h>
#include <filament/Viewport.h>
#include <math/vec4.h>
#include <utils/EntityManager.h>
#include <utils/Entity.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

namespace shohin {
namespace {
struct Vertex { float x,y,z; };
struct Mesh { filament::VertexBuffer* vb=nullptr; filament::IndexBuffer* ib=nullptr; utils::Entity entity{}; };
}
struct FilamentRenderer::Impl {
 filament::Engine* engine=nullptr; filament::SwapChain* swapChain=nullptr; filament::Renderer* renderer=nullptr;
 filament::Scene* scene=nullptr; filament::View* view=nullptr; filament::Camera* camera=nullptr;
 utils::Entity cameraEntity{}; filament::Material* material=nullptr; filament::Skybox* skybox=nullptr;
 std::vector<filament::MaterialInstance*> materials; std::vector<Mesh> meshes;
 std::uint32_t width=1,height=1;
 std::vector<std::vector<Vertex>> vertexStorage; std::vector<std::vector<std::uint16_t>> indexStorage;

 filament::MaterialInstance* makeMaterial(float r,float g,float b) {
  auto* m=material->createInstance();
  m->setParameter("baseColor",filament::RgbaType::LINEAR,filament::math::float4{r,g,b,1.0F});
  materials.push_back(m); return m;
 }
 void addBox(float x0,float y0,float z0,float x1,float y1,float z1,filament::MaterialInstance* mat) {
  vertexStorage.push_back({{x0,y0,z0},{x1,y0,z0},{x1,y1,z0},{x0,y1,z0},{x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1}});
  indexStorage.push_back({0,2,1,0,3,2,4,5,6,4,6,7,0,1,5,0,5,4,3,7,6,3,6,2,0,4,7,0,7,3,1,2,6,1,6,5});
  auto& v=vertexStorage.back(); auto& ix=indexStorage.back();
  Mesh mesh; mesh.entity=utils::EntityManager::get().create();
  mesh.vb=filament::VertexBuffer::Builder().vertexCount(8).bufferCount(1)
   .attribute(filament::VertexAttribute::POSITION,0,filament::VertexBuffer::AttributeType::FLOAT3,0,sizeof(Vertex)).build(*engine);
  mesh.vb->setBufferAt(*engine,0,filament::VertexBuffer::BufferDescriptor(v.data(),v.size()*sizeof(Vertex)));
  mesh.ib=filament::IndexBuffer::Builder().indexCount(36).bufferType(filament::IndexBuffer::IndexType::USHORT).build(*engine);
  mesh.ib->setBuffer(*engine,filament::IndexBuffer::BufferDescriptor(ix.data(),ix.size()*sizeof(std::uint16_t)));
  filament::RenderableManager::Builder(1)
   .boundingBox({{(x0+x1)*0.5F,(y0+y1)*0.5F,(z0+z1)*0.5F},{(x1-x0)*0.5F,(y1-y0)*0.5F,(z1-z0)*0.5F}})
   .material(0,mat).geometry(0,filament::RenderableManager::PrimitiveType::TRIANGLES,mesh.vb,mesh.ib)
   .culling(false).build(*engine,mesh.entity);
  scene->addEntity(mesh.entity); meshes.push_back(mesh);
 }
 void addQuad(float x0,float z0,float x1,float z1,float y,filament::MaterialInstance* mat) {
  vertexStorage.push_back({{x0,y,z0},{x1,y,z0},{x1,y,z1},{x0,y,z1}});
  indexStorage.push_back({0,1,2,0,2,3});
  auto& v=vertexStorage.back(); auto& ix=indexStorage.back();
  Mesh mesh; mesh.entity=utils::EntityManager::get().create();
  mesh.vb=filament::VertexBuffer::Builder().vertexCount(4).bufferCount(1)
   .attribute(filament::VertexAttribute::POSITION,0,filament::VertexBuffer::AttributeType::FLOAT3,0,sizeof(Vertex)).build(*engine);
  mesh.vb->setBufferAt(*engine,0,filament::VertexBuffer::BufferDescriptor(v.data(),v.size()*sizeof(Vertex)));
  mesh.ib=filament::IndexBuffer::Builder().indexCount(6).bufferType(filament::IndexBuffer::IndexType::USHORT).build(*engine);
  mesh.ib->setBuffer(*engine,filament::IndexBuffer::BufferDescriptor(ix.data(),ix.size()*sizeof(std::uint16_t)));
  filament::RenderableManager::Builder(1).boundingBox({{(x0+x1)*0.5F,y,(z0+z1)*0.5F},{(x1-x0)*0.5F,0.1F,(z1-z0)*0.5F}})
   .material(0,mat).geometry(0,filament::RenderableManager::PrimitiveType::TRIANGLES,mesh.vb,mesh.ib)
   .culling(false).build(*engine,mesh.entity);
  scene->addEntity(mesh.entity); meshes.push_back(mesh);
 }
};
FilamentRenderer::FilamentRenderer() noexcept : impl_(std::make_unique<Impl>()) {}
FilamentRenderer::~FilamentRenderer(){shutdown();}
bool FilamentRenderer::initialize(void* nativeWindow,const void* package,std::size_t packageSize) noexcept {
 if(!nativeWindow||!package||packageSize==0)return false;
 shutdown();
 auto& p=*impl_;
 p.engine=filament::Engine::create(filament::Engine::Backend::OPENGL);
 if(!p.engine)return false;
 p.swapChain=p.engine->createSwapChain(nativeWindow);
 p.renderer=p.engine->createRenderer(); p.scene=p.engine->createScene(); p.view=p.engine->createView();
 p.cameraEntity=utils::EntityManager::get().create(); p.camera=p.engine->createCamera(p.cameraEntity);
 p.material=filament::Material::Builder().package(package,packageSize).build(*p.engine);
 if(!p.swapChain||!p.renderer||!p.scene||!p.view||!p.camera||!p.material){shutdown();return false;}
 p.view->setScene(p.scene);p.view->setCamera(p.camera);p.view->setPostProcessingEnabled(true);
 p.view->setAntiAliasing(filament::AntiAliasing::FXAA);
 p.view->setShadowingEnabled(false);
 filament::DynamicResolutionOptions dynamicResolution;
 dynamicResolution.enabled=true;dynamicResolution.homogeneousScaling=true;
 dynamicResolution.minScale={0.72F,0.72F};dynamicResolution.maxScale={1.0F,1.0F};
 dynamicResolution.quality=filament::QualityLevel::LOW;
 p.view->setDynamicResolutionOptions(dynamicResolution);
 p.skybox=filament::Skybox::Builder().color(math::float4{0.20F,0.43F,0.72F,1.0F}).build(*p.engine);
 p.scene->setSkybox(p.skybox);
 p.camera->setProjection(48.0,16.0/9.0,0.1,1200.0,filament::Camera::Fov::VERTICAL);
 p.camera->lookAt({0.0,9.0,24.0},{0.0,0.0,-35.0},{0.0,1.0,0.0});
 auto* sand=p.makeMaterial(0.48F,0.36F,0.22F);
 auto* asphalt=p.makeMaterial(0.075F,0.082F,0.09F);
 auto* paint=p.makeMaterial(0.92F,0.78F,0.32F);
 auto* rock=p.makeMaterial(0.31F,0.27F,0.22F);
 // First Filament test environment: desert ground, long asphalt strip, road markings and mesas.
 p.addQuad(-260,-700,260,180,0,sand);
 p.addQuad(-9,-650,9,100,0.025F,asphalt);
 for(int z=-620;z<100;z+=34)p.addQuad(-0.13F,static_cast<float>(z),0.13F,static_cast<float>(z+15),0.045F,paint);
 p.addQuad(-9.2F,-650,-8.9F,100,0.04F,paint);p.addQuad(8.9F,-650,9.2F,100,0.04F,paint);
 for(int i=0;i<18;i++){
  const float x=(i%2==0?-1.0F:1.0F)*(18.0F+static_cast<float>(i%4)*10.0F);
  const float z=-35.0F-static_cast<float>(i)*34.0F;
  const float half=5.0F+static_cast<float>(i%3)*4.0F;
  const float height=18.0F+static_cast<float>((i*7)%5)*7.0F;
  p.addBox(x-half,0.0F,z-8.0F,x+half,height,z+8.0F,rock);
 }
 resize(p.width,p.height);return true;
}
void FilamentRenderer::resize(std::uint32_t w,std::uint32_t h) noexcept {
 if(!impl_->view||w==0||h==0)return;impl_->width=w;impl_->height=h;
 impl_->view->setViewport(filament::Viewport{0,0,w,h});
 impl_->camera->setProjection(48.0,static_cast<double>(w)/static_cast<double>(h),0.1,1200.0,filament::Camera::Fov::VERTICAL);
}
void FilamentRenderer::renderFrame() noexcept {
 auto& p=*impl_;if(p.renderer&&p.swapChain&&p.view&&p.renderer->beginFrame(p.swapChain)){p.renderer->render(p.view);p.renderer->endFrame();}
}
void FilamentRenderer::shutdown() noexcept {
 if(!impl_||!impl_->engine)return;auto& p=*impl_;
 for(auto& m:p.meshes){p.scene->remove(m.entity);p.engine->destroy(m.entity);p.engine->destroy(m.vb);p.engine->destroy(m.ib);}
 for(auto* m:p.materials)p.engine->destroy(m);
 if(p.material)p.engine->destroy(p.material);
 if(p.camera)p.engine->destroyCameraComponent(p.cameraEntity);
 if(p.view)p.engine->destroy(p.view);if(p.scene)p.engine->destroy(p.scene);if(p.skybox)p.engine->destroy(p.skybox);
 if(p.renderer)p.engine->destroy(p.renderer);if(p.swapChain)p.engine->destroy(p.swapChain);
 utils::EntityManager::get().destroy(p.cameraEntity);
 filament::Engine::destroy(&p.engine);
 p={};
}
bool FilamentRenderer::ready() const noexcept{return impl_&&impl_->engine&&impl_->renderer&&impl_->view;}
}
