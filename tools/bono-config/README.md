# Bono Config

App local para ajustar el comportamiento de Bono (color y tamaño de los ojos, parpadeo, animaciones en reposo, modo escucha/habla) sin recompilar el firmware. Corre en tu compu, guarda perfiles en JSON y los escribe directo en la partición `bono_cfg` del robot.

## Requisitos

- Python 3.
- `esptool` disponible. Exportar el entorno de ESP-IDF es recomendable pero no obligatorio:

  ```
  . ~/esp/esp-idf/export.sh
  ```

  El servidor busca el comando de esptool en este orden: variable de entorno `BONO_ESPTOOL`, luego `~/.espressif/python_env/*/bin/python -m esptool`, y por último `esptool.py` en el PATH. Si encuentra alguno, no hace falta exportar nada.
- Después de aplicar, el robot se reinicia solo.

## Cómo correrlo

```
cd ~/esp/xiaozhi-esp32
python3 tools/bono-config/server.py [--port N] [--no-browser]
```

Por defecto usa el puerto 8765 y abre el navegador solo. Con `--no-browser` no lo abre.

## Perfiles

- Un perfil es un conjunto de valores con nombre, guardado como JSON en `tools/bono-config/profiles/`.
- Podés crear, cargar y guardar perfiles desde la pantalla.
- Los valores fuera de rango se corrigen solos al rango permitido y los inválidos vuelven al default.
- Si un mínimo queda mayor que su máximo (parpadeo, demora en reposo), se intercambian.

## Aplicar al robot

Al aplicar, la app arma una imagen de 4096 bytes (cabecera `BONO` + versión + largo + CRC32 + JSON) y la escribe con esptool solo en el offset `0x10000`, que es la partición `bono_cfg`. No toca nada más: el robot se reinicia, y WiFi y activación quedan como estaban.

Antes de aplicar, cerrá `idf.py monitor` (o cualquier programa que use el puerto serie). Si el puerto está ocupado, la app muestra un error de puerto ocupado y no marca éxito.

## Flasheo completo (una sola vez)

La partición `bono_cfg` viene en la nueva tabla de particiones (`partitions/bono_16m.csv`), así que hay que hacer un flasheo completo una vez para instalarla:

```
cd ~/esp/xiaozhi-esp32 && . ~/esp/esp-idf/export.sh && idf.py -p /dev/cu.usbmodem1101 flash
```

La NVS queda en el mismo lugar, así que el WiFi debería conservarse. Si igual se pierden el WiFi o la activación, el robot simplemente se vuelve a provisionar.

Después de esto, ya no hace falta volver a flashear el firmware para cambiar la configuración: alcanza con aplicar un perfil.

## Ajustes

| Ajuste | Clave | Rango | Default |
|---|---|---|---|
| Color de los ojos | `eye_color` | `#RRGGBB` | `#7DF9FF` |
| Ancho de ojos (%) | `eye_width_percent` | 50 a 150 | 100 |
| Alto de ojos (%) | `eye_height_percent` | 50 a 150 | 100 |
| Separación entre ojos (px) | `eye_gap_px` | 6 a 30 | 18 |
| Parpadeo mínimo (s) | `blink_min_s` | 1 a 15 | 2.5 |
| Parpadeo máximo (s) | `blink_max_s` | 1 a 15 | 5.5 |
| Actividades en reposo | `idle_enabled` | true / false | true |
| Demora mínima en reposo (s) | `idle_delay_min_s` | 5 a 600 | 20 |
| Demora máxima en reposo (s) | `idle_delay_max_s` | 5 a 600 | 40 |
| Duración de actividades (%) | `idle_duration_percent` | 25 a 400 | 100 |
| Escala escuchando (%) | `listening_scale_percent` | 100 a 180 | 135 |
| Escala hablando (%) | `speaking_scale_percent` | 40 a 100 | 62 |
| Color del texto del asistente | `assistant_text_color` | `#RRGGBB` | `#FFFFFF` |

Actividades individuales (`activities`, cada una true / false, todas true por defecto): `look_around`, `follow_ball`, `snooze`, `cross_eyes`, `wander`, `resize_eyes`, `read_book`, `pet`, `cook`.

## Vista previa

A la derecha de la pantalla hay una vista previa en vivo de Bonno (canvas de 128x128 escalado) que reproduce la lógica de `eyes_display.cc`. Se actualiza al mover cualquier control, sin aplicar nada al dispositivo.

- Selector de emoción, botones "Escuchando", "Hablando" (con el texto de ejemplo en el color del asistente), "Reposo" y "Detener".
- El botón ▶ junto a cada actividad en reposo la reproduce una vez en la vista previa, con la duración escalada por "Duración de actividades".
- El parpadeo es automático y usa los tiempos configurados.

El motor está en `preview_engine.js` (pruebas: `node --test tools/bono-config/tests/test_preview_engine.mjs`) y el dibujo en `preview_render.js`.
