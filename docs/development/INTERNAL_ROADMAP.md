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


## Hito D — Recuperación de compilación y doble destino (en desarrollo)

Objetivo: conservar AI Background Studio como aplicación independiente de Windows y añadir un plugin nativo de filtro para OBS Studio. Ambos destinos deben reutilizar el motor de segmentación y las operaciones compartidas siempre que sea técnicamente seguro. La aplicación independiente no se elimina ni se convierte en una dependencia de OBS.

### D0 — Corrección de compilación detectada por CI
- [x] D0.1. Corregir la declaración `final` de `CompositedPreview`: Qt QML genera una subclase interna al registrar el tipo, por lo que el tipo registrado no puede ser `final`.
- [x] D0.2. Recompilar aplicación y ejecutar CTest en Windows y Linux; registrar resultados reales.

Diagnóstico CI del commit main `99954101e65d9125a5cbcc55c94ac91696f996ff`: Windows y Linux fallan en `src/main.cpp` al registrar `CompositedPreview` con `qmlRegisterType`, debido a que la clase está declarada `final`. La configuración CMake termina correctamente en ambos sistemas. No se ha validado aún el build completo ni los tests.

### Hito E — Plugin nativo OBS (seis etapas)

- [x] E1. Revisar la API oficial de libobs, ABI, ciclo de vida de módulos, filtros de vídeo y compatibilidad de versiones OBS para Windows. Base verificada contra la documentación oficial OBS Studio 33.1.0; confirmar ABI/versión exacta del SDK al fijar la matriz Windows.
- [ ] E2. Definir una frontera de motor reutilizable que no obligue al plugin OBS a cargar Qt/QML ni a depender de la aplicación independiente.
- [ ] E3. Crear el módulo nativo OBS y registrar un filtro de vídeo con propiedades, configuración y ciclo de vida válidos.
- [ ] E4. Adaptar la entrada de fotogramas OBS al motor de segmentación y devolver el vídeo compuesto conservando formato, timestamps y sincronización.
- [ ] E5. Añadir configuración del filtro: modelo ONNX, umbral, calidad/rendimiento, fondo transparente/imagen/vídeo/desenfoque y estado.
- [ ] E6. Configurar compilación Windows x64 contra el SDK/libobs de OBS, empaquetado instalable en la ruta de plugins, pruebas de carga en OBS y documentación de instalación.

Criterios de aceptación del Hito E:
- El artefacto es un módulo nativo OBS cargable, no una aplicación externa ni una cámara virtual simulada.
- OBS reconoce el filtro en una fuente de vídeo y puede activarlo/desactivarlo sin bloquear la interfaz.
- El filtro conserva el motor y la aplicación independiente; no se duplican implementaciones de IA innecesariamente.
- La configuración del filtro persiste y se libera correctamente al cerrar o quitar la fuente.
- Se valida en una instalación real de OBS para Windows x64. Un build del módulo por sí solo no se presentará como prueba de funcionamiento en OBS.

### Regla de doble destino
- `AI_BACKGROUND_STUDIO_BUILD_APP=ON`: compila la aplicación Qt independiente (destino existente).
- `AI_BACKGROUND_STUDIO_BUILD_OBS_PLUGIN=ON`: compila el módulo OBS nativo (nuevo destino, opcional y aislado).
- Los destinos se pueden compilar por separado o juntos; desactivar uno no debe eliminar archivos ni romper el otro.
- No introducir Qt/QML como dependencia obligatoria de libobs.
- No borrar, renombrar ni simplificar funcionalidades actuales de la aplicación.



### E1 — Decisiones técnicas verificadas (2026-12-09)
- El plugin será un módulo dinámico nativo de libobs, no un proceso externo: `MODULE` enlazado a `libobs`.
- Punto de entrada obligatorio: `OBS_DECLARE_MODULE()` y `obs_module_load()`; el módulo registra el filtro con `obs_register_source()`.
- El filtro se representa como `obs_source_info` con `type = OBS_SOURCE_TYPE_FILTER` y `output_flags = OBS_SOURCE_VIDEO`; los callbacks de creación, actualización, destrucción y render se mantienen dentro del ciclo de vida de libobs.
- El procesamiento de imagen debe usar el pipeline gráfico de OBS desde `video_render` (contexto gráfico activo) y el patrón `obs_source_process_filter_begin/end`; no se hará readback CPU/GPU por frame como camino por defecto.
- El SDK del plugin se debe fijar a una versión concreta de OBS/libobs para evitar asumir compatibilidad ABI entre versiones. El build aislado no prueba carga real: sigue siendo obligatorio el smoke test en OBS Windows x64.
- Referencias oficiales consultadas: https://docs.obsproject.com/plugins ; https://docs.obsproject.com/reference-sources ; https://docs.obsproject.com/graphics .

- 2026-12-09: D0.1/D0.2 cerrados en PR #2. GitHub Actions run `48206188168` (#34): Windows 2022 y Ubuntu 24.04 configuraron y compilaron correctamente, CTest pasó en ambos y smoke test de ejecución pasó en ambos. No equivale a validación del plugin OBS, que aún no está implementado.

- 2026-12-09: E2 iniciado: se añadió `src/core/CoreFrame.h`, contrato estándar C++20 sin dependencias Qt/QML/libobs para vistas de fotogramas, formatos de píxel, opciones y motor de segmentación; se añadieron pruebas de validez de stride, formatos, punteros nulos y límites en `tests/core_frame_contract_test.cpp`, registradas en CMake. E2 sigue abierto hasta conectar el backend de inferencia compartido y sus adaptadores de host; no declarar aún reutilización funcional.
- 2026-12-09: reparación adicional encontrada durante revisión del adaptador ONNX: se eliminó una secuencia literal `\\n` que quedaba dentro de `src/SegmentationEngine.cpp` antes de leer la forma de salida. La corrección evita un error de sintaxis cuando `AI_BACKGROUND_STUDIO_WITH_ONNXRUNTIME=ON`; todavía falta ejecutar una compilación específica con ONNX Runtime habilitado.

### E2 — Primer módulo nativo OBS (2026-12-09)
- [x] Añadir target CMake opcional `AI_BACKGROUND_STUDIO_BUILD_OBS_PLUGIN`, independiente del target Qt de escritorio.
- [x] Añadir entrada de módulo con `OBS_DECLARE_MODULE()` y `obs_module_load()`.
- [x] Registrar un filtro de vídeo nativo con callbacks de creación, actualización, destrucción, propiedades y render.
- [x] Añadir ajustes persistentes para ruta de modelo ONNX y umbral.
- [x] Añadir locale y estructura de instalación OBS `bin/64bit` + `data/locale`.
- [x] Añadir compilación de plugin a CI Linux con el SDK `libobs-dev`.
- [ ] Ejecutar CI del target libobs y corregir cualquier incompatibilidad de API/CMake.
- [ ] Implementar el backend ONNX sin Qt detrás de `ISegmentationEngine` y compartirlo con la aplicación.
- [ ] Conectar la máscara al compositor gráfico OBS; actualmente el filtro nativo registra y pasa el vídeo sin modificar.
- [ ] Compilar y probar carga real en OBS Windows x64.
