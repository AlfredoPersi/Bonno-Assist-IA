# Bonno: contexto del proyecto (handoff)

Documento para retomar el trabajo en un proyecto/sesión nueva. Estado al 2026-12-16.

## 1. Qué es Bonno

Robot de escritorio con IA ("Bonno", doble N). Basado en el firmware **Xiaozhi** (ESP-IDF 6.1).

- **Hardware:** ESP32-S3 DevKitC-1 N16R8, pantalla ST7735 128x128, micrófono INMP441.
- **Board:** `robot-s3-st7735` (`main/boards/robot-s3-st7735/`).
- **Repo local:** `/Users/alfredopersi/esp/xiaozhi-esp32`. Rama local `bono-settings`; remoto `bono` = https://github.com/AlfredoPersi/Bonno-Assist-IA (todo en `master`).
- **Idioma de trabajo:** español rioplatense, respuestas cortas.

## 2. Estado actual

- Todo lo hecho desde `ded77a9` (rework de la pelota, rollback de rotación, herramientas MCP, pantallas de reloj y clima, reloj como actividad de reposo) quedó **commiteado y pusheado** a `bono/master` desde la rama local `bono-settings` (el 2026-12-16, a pedido del usuario).
- Regla del usuario: **commitear/pushear solo si lo pide explícitamente**. Tampoco correr tests ni reviews por cuenta propia (los subagentes sí se pueden usar libremente).
- El último firmware (con reloj en reposo) compila, pero **no se probó en el robot**. Usuario debe flashear y verificar.
- Build: `xiaozhi.bin` 0x3367d0, 18% libre en la partición de app.

## 3. Arquitectura de los ojos (`eyes_display.cc/.h`)

- `EyesDisplay` es subclase de `SpiLcdDisplay`, sobre **LVGL 9.5**.
- Tick lógico de 50 ms y tick de movimiento de 25 ms con propiedades suavizadas (easing).
- Matemática entera espejada entre C++ (truncamiento) y JS (`div`/`Math.trunc`) para que la vista previa coincida con el robot.
- **Regla de diseño:** todo cambio en la pantalla de Bonno debe ser una transición suave (easing), nunca un salto. También está en el `AGENTS.md` de la board.

### Pantallas de información (`InfoMode {kNone, kClock, kWeather}`)
- Corren con estado independiente, manejadas desde `StepIdle`. `RegisterUserActivity` no las cancela; solo se cierran antes si el robot pasa a Listening después de haber hablado (`info_saw_speaking_`).
- **Reloj:** los ojos se disuelven en partículas y forman HH:MM digital.
- **Clima:** ojos más chicos (`kWeatherEyeScalePercent=45`, `kWeatherEyeOffsetY=-24`) que se mueven arriba/abajo, ícono por condición, °C actual, máx/mín y humedad %.
- Constantes clave: `kClockHoldEndTick=150`, `kClockEndTick=196`, `kWeatherFadeOutTick=236`, `kWeatherEndTick=262`, `kInfoEyeShrinkPercent=30`.
- Funciones: `BeginInfo/FinishInfo/StepInfo/StepInfoClock/StepInfoWeather/StepInfoProps/SetEyesVisible`, `CreateInfoScene/CreateWeatherScene` (llamadas desde `CreateProps`).

### Reloj como actividad de reposo (último cambio)
- `enum class IdleActivity` ganó `kClock` (último valor). Es el **bit 9** de `config_.activities_mask`, que mapea a `options[i]` en `StartRandomActivity`.
- Si se elige el reloj: `StartClock(hour, minute)` y return sin setear `activity_` (por eso el log "Idle activity started: N" imprime 0).
- Se omite si no hay hora válida: `LocalTimeOfDay()` usa `time(nullptr) >= kMinValidEpoch (1700000000)` y `gmtime_r` (el epoch ya viene con offset local).
- `ShowClock` (tool MCP) toma `DisplayLockGuard` y llama `StartClock`.

## 4. Herramientas MCP (`bono_features.cc/.h`)

`RegisterBonoFeatures(EyesDisplay*)` registra: reloj (`self.clock.get_time`), timer, recordatorios, clima (`self.weather.get`), hábitos y luz WiZ/Yeelight (disponible pero sin uso: probablemente el usuario no use luces).

- **Clima:** Open-Meteo (`api.open-meteo.com`, HTTPS). `ParseForecast` + `eyes_->ShowWeather` + `DescribeReading`. **Ciudad por defecto: La Plata, Buenos Aires, Argentina** (-34.9215, -57.9545). Claves NVS: `dcity/dlat/dlon`.
- Módulos host-testables en C++ (clock, reminders, habits, weather, wiz) con tests en `main/boards/robot-s3-st7735/tests/`.
- Verificado en el robot por logs: llamada de la tool, HTTPS, respuesta hablada, La Plata.
- **Heap:** mínimo bajó a ~31.7 KB tras el clima (antes apuntaba a ~40 KB). Estable, sin fuga, bloque más grande 98 KB. Vigilar `heap[periodic]`.

## 5. Config de actividades y app de configuración

- Imagen de configuración con **vectores dorados** (CRC + prefijo hex) compartidos entre Python (`tests/vectors.json`) y el test del parser C++.
- Ahora son **10 actividades**: `kActivityKeys` termina en `"clock"`, `kBonoActivityCount = 10`, máscara completa `0x3FF` (antes `0x1FF`).
- Perfiles viejos sin la casilla del reloj quedan con el reloj **activado**.
- Archivos tocados: `bono_config_parser.cc/.h`, `tests/test_bono_config_parser.cc`, `tools/bono-config/bono_image.py` (`ACTIVITY_KEYS`), `tests/vectors.json`, `tests/test_bono_image.py`.
- **App de configuración / vista previa** (`tools/bono-config/`): `index.html`, `preview_engine.js`, `preview_render.js`.
  - `preview_engine.js`: `createEngine(initialConfig, rng, clockNow)`; `startActivity('clock')` llama `showClock(h, m)`; expone `showClock, showWeather, infoMode, stopInfo`.
  - `index.html`: actividad `["clock","Mostrar la hora"]`; el botón ▶ de la actividad reemplaza al botón "Reloj" separado; selector de tipo de clima + botón "Clima".
  - Servida en http://127.0.0.1:8765/ (recarga fuerte: Cmd+Shift+R).

## 6. Comandos útiles

```bash
# Build
cd ~/esp/xiaozhi-esp32 && . ~/esp/esp-idf/export.sh && ninja -C build

# Logs del robot (salir con Ctrl+]; solo un proceso puede tener el puerto /dev/cu.usbmodem101)
cd ~/esp/xiaozhi-esp32 && . ~/esp/esp-idf/export.sh && idf.py monitor

# Tests del parser C++ (host)
sh main/boards/robot-s3-st7735/tests/run_host_tests.sh

# Tests de la vista previa (62 pasan) y de Python (31 pasan)
cd tools/bono-config && node --test tests/test_preview_engine.mjs
cd tools/bono-config && python3 -m unittest discover -s tests
```

## 7. Pendientes

1. Flashear y probar en el robot el reloj como actividad de reposo (debe aparecer solo, con hora sincronizada; se desactiva con "Mostrar la hora").
2. Commitear/pushear solo cuando el usuario lo pida (trailer: `Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>`).
3. **Wake word:** el modelo no se encuentra (aparece en el log).
4. Parlante/amplificador (audio de salida).
5. Tabla de pines para el próximo hardware.
6. **Revocar el GitHub PAT** que se pegó antes en el chat.
7. Actualizar el grafo (graphify) tras los cambios de código.
8. El usuario pasa las features a su propia lista en Excel.
9. El usuario debe hacer `/login` para claude-mem.
10. Opcional: seguir el mínimo de heap (31.7 KB).

## 8. Preferencias del usuario (para el nuevo proyecto)

- Respuestas cortas, en español.
- Cada cambio visual de Bonno debe ser una transición suave.
- No commitear ni correr tests sin que lo pida.
- Estilo de código: interfaces sin comentarios; clases con comentarios solo si la lógica es difícil; comentarios breves; nombres de métodos que describan qué hacen o devuelven.
- Si hay `graphify-out/`, consultar el grafo primero.

## 9. Ideas de features (README)

El README separa las features MCP implementadas de las ideas pendientes. Lo implementado: reloj, timer, recordatorios, clima, hábitos, luz WiZ. Las ideas pendientes siguen listadas ahí.
