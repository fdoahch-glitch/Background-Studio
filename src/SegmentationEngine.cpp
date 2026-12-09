#include "SegmentationEngine.h"
#include <QFileInfo>
#include <algorithm>
#include <cmath>
#ifdef AI_BACKGROUND_STUDIO_WITH_ONNXRUNTIME
#include <onnxruntime_cxx_api.h>
#include <QFile>
#include <array>
#include <vector>
#include <string>
#endif
bool isUsableSegmentationModel(const QString &path, QString *reason) {
 const QFileInfo f(path);
 if (!f.exists() || !f.isFile()) { if(reason)*reason="No se encontró el archivo del modelo ONNX."; return false; }
 if (!f.isReadable() || f.size()<1024) { if(reason)*reason="El modelo está vacío o no se puede leer."; return false; }
 if (f.suffix().compare("onnx",Qt::CaseInsensitive)!=0) { if(reason)*reason="El modelo debe tener extensión .onnx."; return false; }
 if(reason)reason->clear(); return true;
}
QImage makeSegmentationMask(const float *v,int w,int h,float threshold) {
 if(!v||w<=0||h<=0||w>8192||h>8192)return {};
 QImage mask(w,h,QImage::Format_Grayscale8); if(mask.isNull())return {};
 const float cut=std::clamp(threshold,0.0f,1.0f);
 for(int y=0;y<h;++y){uchar *line=mask.scanLine(y);for(int x=0;x<w;++x){
  float p=v[static_cast<size_t>(y)*static_cast<size_t>(w)+static_cast<size_t>(x)];
  if(!std::isfinite(p))p=0;
  if(p<0||p>1)p=1.0f/(1.0f+std::exp(-std::clamp(p,-16.0f,16.0f)));
  line[x]=p>=cut?255:0;
 }} return mask;
}
#ifdef AI_BACKGROUND_STUDIO_WITH_ONNXRUNTIME
namespace {
class OnnxEngine final:public SegmentationEngine {
 Ort::Env m_env{ORT_LOGGING_LEVEL_WARNING,"AIBackgroundStudio"};
 std::unique_ptr<Ort::Session> m_session;
 std::string m_input,m_output;
public:
 bool loadModel(const QString &path,QString *error) override {
  QString why;if(!isUsableSegmentationModel(path,&why)){if(error)*error=why;return false;}
  try {
   Ort::SessionOptions opt;opt.SetIntraOpNumThreads(2);opt.SetInterOpNumThreads(1);
   opt.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
   #ifdef _WIN32
   const std::wstring nativePath=path.toStdWString();
   m_session=std::make_unique<Ort::Session>(m_env,nativePath.c_str(),opt);
#else
   const QByteArray nativePath=QFile::encodeName(path);
   m_session=std::make_unique<Ort::Session>(m_env,nativePath.constData(),opt);
#endif
   if(m_session->GetInputCount()!=1||m_session->GetOutputCount()<1){m_session.reset();if(error)*error="Se requiere una entrada y al menos una salida.";return false;}
   Ort::AllocatorWithDefaultOptions a;
   auto in=m_session->GetInputNameAllocated(0,a);auto out=m_session->GetOutputNameAllocated(0,a);
   m_input=in.get();m_output=out.get();if(error)error->clear();return true;
  }catch(const std::exception&e){m_session.reset();if(error)*error=QString::fromUtf8(e.what());return false;}
 }
 QImage segment(const QImage &src,float threshold,QString *error) override {
  if(!m_session||src.isNull()){if(error)*error="Motor no cargado o frame vacío.";return {};}
  try {
   constexpr int n=256;QImage im=src.convertToFormat(QImage::Format_RGB888).scaled(n,n,Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
   std::vector<float> data(3*n*n);
   for(int y=0;y<n;++y){const uchar*r=im.constScanLine(y);for(int x=0;x<n;++x){size_t i=size_t(y*n+x);data[i]=r[x*3]/255.f;data[n*n+i]=r[x*3+1]/255.f;data[2*n*n+i]=r[x*3+2]/255.f;}}
   const std::array<int64_t,4> dims{1,3,n,n};auto mem=Ort::MemoryInfo::CreateCpu(OrtArenaAllocator,OrtMemTypeDefault);
   auto tensor=Ort::Value::CreateTensor<float>(mem,data.data(),data.size(),dims.data(),dims.size());
   const char* ins[]={m_input.c_str()};const char* outs[]={m_output.c_str()};
   auto result=m_session->Run(Ort::RunOptions{nullptr},ins,&tensor,1,outs,1);
   if(result.empty()||!result[0].IsTensor()){if(error)*error="Salida ONNX no válida.";return {};}
   auto info=result[0].GetTensorTypeAndShapeInfo();
   if(info.GetElementType()!=ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT){if(error)*error="El modelo debe entregar una máscara float.";return {};}\n   auto shape=info.GetShape();
   if(shape.size()<2){if(error)*error="La salida no contiene dimensiones de máscara.";return {};}
   int h=int(shape[shape.size()-2]),w=int(shape.back());
   if(w<=0||h<=0||w>8192||h>8192||info.GetElementCount()<size_t(w)*size_t(h)){if(error)*error="Dimensiones de máscara no compatibles.";return {};}
   QImage mask=makeSegmentationMask(result[0].GetTensorData<float>(),w,h,threshold);
   if(error)error->clear();return mask.scaled(src.size(),Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
  }catch(const std::exception&e){if(error)*error=QString::fromUtf8(e.what());return {};}
 }
 QString backendName()const override{return "ONNX Runtime CPU";}
};
}
std::unique_ptr<SegmentationEngine> createSegmentationEngine(){return std::make_unique<OnnxEngine>();}
#else
namespace { class UnavailableEngine final:public SegmentationEngine {
public:
 bool loadModel(const QString&,QString*e)override{if(e)*e="Esta compilación no incluye ONNX Runtime. Activa AI_BACKGROUND_STUDIO_WITH_ONNXRUNTIME.";return false;}
 QImage segment(const QImage&,float,QString*e)override{if(e)*e="ONNX Runtime no disponible.";return {};}
 QString backendName()const override{return "No instalado";}
};}
std::unique_ptr<SegmentationEngine> createSegmentationEngine(){return std::make_unique<UnavailableEngine>();}
#endif
