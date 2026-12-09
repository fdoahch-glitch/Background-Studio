# Hoja de ruta interna de desarrollo — AI Background Studio

> Registro de continuidad para desarrollo. No forma parte de la interfaz ni del runtime de la aplicación.
> Regla obligatoria: antes de cada tarea, revisar esta hoja y los archivos implicados; añadir capacidades sin eliminar funciones, recursos ni código previamente aprobado. No reescribir hitos cerrados. Marcar una tarea como completada solo después de revisar cambios y pruebas.

## Historial consolidado

### Hito A — Captura de cámara (6/6 completado previamente)
- [x] A1. Detección automática de cámaras.
- [x] A2. Selector de dispositivo y actualización al conectar/desconectar.
- [x] A3. Captura en vivo con permisos y estados.
- [x] A4. Vista previa de vídeo.
- [x] A5. Selección de resolución y frecuencia de captura.
- [x] A6. FramePipeline con estadísticas y entrega de fotogramas.

### Hito B — Motor base de segmentación (6/6 implementado en la rama; verificación integral pendiente)
- [x] B1. Contrato independiente del proveedor de inferencia.
- [x] B2. Adaptador ONNX Runtime CPU opcional.
- [x] B3. Validación de modelos ONNX locales.
- [x] B4. Preprocesamiento RGB y conversión de salida a máscara.
- [x] B5. Servicio asíncrono con cola limitada y descarte de fotogramas obsoletos.
- [x] B6. Controles de carga, activación, umbral y estadísticas.
- [ ] B7. Verificación de compilación y pruebas integrales del hito (pendiente; no afirmar que está validado hasta ejecutarlo).

Incidencia heredada detectada al revisar B2: src/SegmentationEngine.cpp contiene una secuencia literal de barra invertida + n antes de la lectura de dimensiones de salida, que puede impedir compilar con ONNX Runtime habilitado. Registrar y corregir únicamente como reparación necesaria y aislada si la verificación de compilación lo exige; no reestructurar el adaptador.

## Hito C — Compositor de fondo (6 tareas)

Estado actual: **6/6 implementadas; verificación de compilación y ejecución pendiente**. Se ejecuta en esta rama: feature/segmentation-engine-six-stages.

- [x] C1. Contratos y tipos del compositor: entrada de frame original + máscara, salida RGBA; definir interfaces y límites de tamaño/formato. Añadir archivos nuevos y pruebas unitarias; no modificar FramePipeline ni el motor ONNX.
- [x] C2. Refinamiento de máscara: suavizado, reducción de ruido, feathering de bordes y control de intensidad. Procesamiento determinista y pruebas de bordes/casos límite.
- [x] C3. Composición alfa: aplicar máscara refinada sobre primer plano y producir imagen compuesta con transparencia correcta, sin alterar el frame fuente.
- [x] C4. Fondo estático: cargar imagen local, ajustar escala/recorte y componerla detrás del sujeto.
- [x] C5. Fondo dinámico y desenfoque: fuente de vídeo con actualización acotada y opción de desenfoque del fondo; evitar crecimiento de memoria y bloquear la UI.
- [x] C6. Integración en vista previa y controles: modos transparente/imagen/vídeo/desenfoque, selector de archivo, parámetros de borde e intensidad, estado y pruebas de integración.

### Criterios de cierre del Hito C
- Las seis tareas C1–C6 implementadas y verificadas.
- La cámara original y el motor de segmentación conservan su comportamiento.
- Procesamiento fuera del hilo de interfaz y buffers acotados.
- Pruebas unitarias para máscara, alfa, escalado, límites y selección de fondo.
- Documentación actualizada con limitaciones reales.
- No declarar sustitución de fondo funcional si solo existe una máscara o una vista previa simulada.

## Protocolo obligatorio para cada tarea
1. Leer esta hoja y confirmar el siguiente checkbox pendiente.
2. Revisar los archivos completos que se relacionan con la tarea y sus dependencias.
3. Identificar puntos de extensión; preferir archivos nuevos y conexiones aditivas.
4. No borrar, renombrar, simplificar ni reescribir código de hitos cerrados.
5. Implementar una sola tarea y añadir pruebas.
6. Revisar diff y compatibilidad; ejecutar pruebas disponibles sin disparar GitHub Actions.
7. Actualizar este documento: marcar [x] solo si la tarea está realmente implementada; anotar archivos y resultado.
8. Indicar explícitamente la siguiente tarea pendiente.
9. Subir los cambios solo a la rama de desarrollo. No crear PR, no hacer merge y no ejecutar Actions hasta autorización expresa y cierre de las seis tareas.

## Registro de cambios
- 2026-12-08: hoja creada tras revisar los archivos principales del motor y de la interfaz. Se confirma el inicio del Hito C en C1.
- 2026-12-08: C1 implementada en BackgroundCompositor.h/.cpp: contrato de composición, modos y configuración.
- 2026-12-08: C2 implementada en BackgroundCompositor.cpp: suavizado de máscara, feathering y límites de radio.
- 2026-12-08: C3 implementada en BackgroundCompositor.cpp: salida RGBA con alfa de máscara y composición SourceOver.
- 2026-12-08: C4 implementada en BackgroundCompositorService.cpp: carga de imagen local y ajuste cover.
- 2026-12-08: C5 implementada en BackgroundCompositorService.cpp: entrada de vídeo QVideoSink y modo de desenfoque CPU con radio limitado.
- 2026-12-08: C6 implementada en Main.qml, main.cpp, CompositedPreview.h/.cpp y BackgroundCompositorService.h/.cpp: controles, diálogos de selección y vista previa.
- 2026-12-08: añadidas pruebas unitarias de máscara, alfa, escalado, imagen, vídeo, desenfoque y límite de memoria en tests/background_compositor_test.cpp; registradas en CMake.
- 2026-12-08: actualizadas README.md y docs/ARCHITECTURE.md. Pendiente compilar y ejecutar CTest en Windows y Linux; no se ha ejecutado GitHub Actions ni se ha medido rendimiento con cámara/modelo reales.

- 2026-12-08: revisión estática adicional: diálogos y reproductor quedaron dentro del ApplicationWindow (un único objeto raíz), controles laterales dentro de ScrollView, vista previa conserva relación de aspecto e imagen estática se decodifica en el worker. La compilación aún no se ha ejecutado porque el entorno de trabajo no dispone de Qt 6; no se disparan workflows.
