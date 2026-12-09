#include "SegmentationService.h"
#include <algorithm>
#include <QMetaObject>
SegmentationService::SegmentationService(QObject*p):QObject(p),m_engine(createSegmentationEngine()),m_worker(&SegmentationService::workerLoop,this){}
SegmentationService::~SegmentationService(){m_stopping.store(true);m_wake.notify_one();if(m_worker.joinable())m_worker.join();}
bool SegmentationService::enabled()const{return m_enabled.load();}
QString SegmentationService::status()const{std::lock_guard<std::mutex>l(m_mutex);return m_status;}
quint64 SegmentationService::processedFrames()const{return m_processed.load();}
quint64 SegmentationService::droppedFrames()const{return m_dropped.load();}
QString SegmentationService::backend()const{return m_engine->backendName();}
void SegmentationService::setEnabled(bool value){
 if(value){std::lock_guard<std::mutex>l(m_mutex);if(m_status.startsWith("Modelo listo")){m_enabled.store(true);m_status="Segmentación activa";}else{m_enabled.store(false);}}
 else{m_enabled.store(false);std::lock_guard<std::mutex>l(m_mutex);m_status="Segmentación detenida";}
 emit stateChanged();
}
bool SegmentationService::loadModel(const QString&path){
 setEnabled(false);QString error;bool ok=false;{std::lock_guard<std::mutex>l(m_engineMutex);ok=m_engine->loadModel(path,&error);}
 {m_modelLoaded.store(ok);std::lock_guard<std::mutex>l(m_mutex);m_status=ok?QString("Modelo listo · ")+m_engine->backendName():QString("No se pudo cargar: ")+error;}
 emit stateChanged();return ok;
}
void SegmentationService::setThreshold(double v){m_threshold.store(float(std::clamp(v,0.05,0.95)));}
void SegmentationService::submitFrame(const QVideoFrame&f){
 if(!enabled()||!f.isValid()||m_stopping.load())return;
 {std::lock_guard<std::mutex>l(m_mutex);if(m_pending)m_dropped.fetch_add(1);m_pending=f;}m_wake.notify_one();
}
void SegmentationService::workerLoop(){
 while(!m_stopping.load()){
  QVideoFrame frame;{std::unique_lock<std::mutex>l(m_mutex);m_wake.wait(l,[this]{return m_stopping.load()||m_pending.has_value();});if(m_stopping.load())break;frame=*m_pending;m_pending.reset();}
  if(!enabled())continue;QImage image=frame.toImage();if(image.isNull())continue;QString error;QImage mask;
  {std::lock_guard<std::mutex>l(m_engineMutex);mask=m_engine->segment(image,m_threshold.load(),&error);}
  if(!mask.isNull()){m_processed.fetch_add(1);emit maskReady(mask);emit statsChanged();}
  else if(!error.isEmpty()){m_enabled.store(false);{std::lock_guard<std::mutex>l(m_mutex);m_status="Error de segmentación: "+error;}QMetaObject::invokeMethod(this,[this]{emit stateChanged();},Qt::QueuedConnection);}
 }
}
