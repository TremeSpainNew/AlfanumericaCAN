# Panel alfanumérico CAN

ESP32-S3 Super Mini con GPIO12 a TX y GPIO11 a RX del módulo SN65HVD230. Conecta GND común y CANH/CANL al bus. La matriz NeoPixel GRB 8×8 recibe datos por GPIO13 (DIN), con filas lineales, giro de 180° y brillo 32/255.

Los pines se definen en [include/config.h](include/config.h). Si tu PCB sigue el esquema original, cambia `Pins::led` de 13 a 4 antes de compilar.

PlatformIO utiliza el perfil esp32-s3-devkitc-1 con flash de 4 MB y consola USB CDC. GPIO5 (SWF) queda reservado sin función.

## Dirección CAN por DIP

Reinicia el panel después de cambiar los interruptores. Al arrancar, el firmware lee GPIO1–4 con resistencias internas de pull-up y muestra el ID en la consola a 115200 baudios. ON conecta a GND. Suma a 0x100 los valores de los DIP activos (1, 2, 4 y 8 respectivamente).

| DIP 1 (GPIO1) | DIP 2 (GPIO2) | DIP 3 (GPIO3) | DIP 4 (GPIO4) | ID CAN |
|---|---|---|---|---|
| OFF | OFF | OFF | OFF | 0x100 |
| ON | OFF | OFF | OFF | 0x101 |
| OFF | ON | OFF | OFF | 0x102 |
| ON | ON | OFF | OFF | 0x103 |
| OFF | OFF | ON | OFF | 0x104 |
| ON | OFF | ON | OFF | 0x105 |
| OFF | ON | ON | OFF | 0x106 |
| ON | ON | ON | OFF | 0x107 |
| OFF | OFF | OFF | ON | 0x108 |
| ON | OFF | OFF | ON | 0x109 |
| OFF | ON | OFF | ON | 0x10A |
| ON | ON | OFF | ON | 0x10B |
| OFF | OFF | ON | ON | 0x10C |
| ON | OFF | ON | ON | 0x10D |
| OFF | ON | ON | ON | 0x10E |
| ON | ON | ON | ON | 0x10F |

## Protocolo

CAN clásico a 500 kbit/s. Cada trama de datos con el ID estándar seleccionado por DIP contiene una indicación ASCII completa de hasta 8 bytes. Se admite relleno a la derecha con espacios o ceros binarios. Se ignoran tramas remotas, extendidas y otros identificadores.

| Texto | Datos hexadecimales | Resultado |
| --- | --- | --- |
| A | 41 | Letra A |
| 7 | 37 | Dígito 7 |
| 60 | 36 30 | Número 60 |
| R | 52 | Flecha hacia arriba sin cifra |
| D5 | 44 35 | Flecha derecha y 5 |
| D50 | 44 35 30 | Flecha derecha y 50 |
| I30 | 49 33 30 | Flecha izquierda con velocidad |
| Apagado | 41 70 61 67 61 64 6F | Panel en blanco |

Admite letras sin distinguir mayúsculas, números de 0 a 199 sin ceros iniciales, direcciones I/D/R seguidas de una cifra de 0 a 9 o una decena de 10 a 90 y códigos FF10A, FF10B (intermitente) y FF11A. Una R o r sola muestra una flecha hacia arriba sin cifra.

Arranca apagado. Una trama vacía o desconocida del ID configurado borra la pantalla. Si falla la comunicación, la indicación se borra y hace falta una nueva orden para volver a encenderla.

## Supervisión del bus

Actualiza primero ETHtoCAN y después los paneles. El emisor envía cada segundo una trama de datos estándar con ID 0x110 y dos bytes ASCII `HB` (48 42 en hexadecimal). Reserva esa dirección para el emisor. El latido continúa si se pierde MQTT, pues solo supervisa el enlace CAN.

El panel se apaga al pasar 3000 ms sin un latido válido ni datos para su ID. Cambia `canTimeoutMs` en `include/config.h` para ajustar el plazo. Con emisores antiguos sin latido usa 0 para deshabilitar el temporizador. Los estados de error pasivo y bus off del controlador apagan la pantalla incluso con el temporizador deshabilitado. En bus off se solicita recuperación automática.

Para comprobarlo, manda una A al panel y espera cinco segundos con el emisor activo. Debe seguir visible. Apaga el emisor y comprueba que la matriz queda en blanco unos tres segundos después del último mensaje. Al volver los latidos debe seguir apagada hasta que reciba una orden para su ID.

## Señales de paso a nivel (PN)

Envía cinco bytes ASCII al ID seleccionado por DIP. El panel genera los destellos localmente, sin repetir la trama.

| Código | Datos hexadecimales | Indicación en la matriz |
|---|---|---|
| FF10A | 46 46 31 30 41 | PN protegido, doble horquilla blanca fija |
| FF10B | 46 46 31 30 42 | PN protegido, doble horquilla blanca intermitente |
| FF11A | 46 46 31 31 41 | PN sin protección, X amarilla intermitente |

Las señales intermitentes alternan 500 ms encendidas y 500 ms apagadas. Envía `Apagado` para borrar la indicación. Dibujos adaptados a 8×8 a partir de [iGuadix, Paso a nivel](https://www.iguadix.es/content/paso-nivel).

## Verificación

Compila con `pio run`. Para probar el decodificador en el ordenador ejecuta `c++ -std=c++17 -Iinclude test/indications.cpp -o /tmp/alfacan-test && /tmp/alfacan-test`.

## Diagnóstico por USB serie

Abre el monitor de PlatformIO a 115200 baudios. Cada trama procesada del ID seleccionado muestra su longitud (DLC), bytes hexadecimales, texto ASCII y resultado. Los bytes no imprimibles aparecen como puntos.

```text
[CAN RX] ID=0x100 DLC=5 HEX=[46 46 31 30 41] ASCII="FF10A" -> OK
[CAN RX] ID=0x100 DLC=0 HEX=[] ASCII="" -> OK APAGADO
[CAN RX] ID=0x100 DLC=3 HEX=[32 30 30] ASCII="200" -> ERROR: comando desconocido, panel apagado
```

OK confirma que el firmware reconoce el comando. El filtro descarta otros ID y el panel conserva solo el último mensaje pendiente si llegan varios en ráfaga.

Cada dos segundos se muestran los pines, la velocidad, el ID seleccionado y los contadores acumulados desde el arranque. Compara dos líneas mientras envías mensajes.

- Si aumenta `total` pero no `para_panel`, revisa el último ID y el formato. Solo se aceptan datos estándar (STD), sin RTR, dirigidos al ID de los DIP.
- Si aumentan los errores, verifica la velocidad, el cableado y la terminación. REC y TEC son los contadores de errores de recepción y transmisión.
- Si sigue en `SIN TRAMAS`, confirma que el emisor transmite y que el transceptor está conectado y alimentado.

Prueba con los DIP en OFF, tras reiniciar, a 500 kbit/s con ID estándar 0x100 (256 decimal), DLC 1 y dato 0x41 (A).

## Autoprueba CAN con un solo panel

Con la alimentación desconectada, separa CANH y CANL del resto de la red. Mantén conectado el SN65HVD230 del panel y comprueba la terminación del módulo. En `include/config.h`, selecciona `constexpr bool canSelfTest = true;`, compila y carga el firmware.

En este modo la matriz permanece apagada. Cada segundo se transmite una A (0x41) al ID de los DIP a 500 kbit/s sin exigir ACK externo. El monitor a 115200 baudios muestra `RESULTADO OK` solo si TWAI confirma TX y recibe una trama estándar del ID y contenido esperados. El contador `flancosRX` indica la actividad de la entrada desde el informe anterior. La prueba local no confirma la comunicación con otro nodo.

Antes de reconectar ETHtoCAN cambia `canSelfTest` a `false`, compila y vuelve a grabar el panel. Desconecta la alimentación para restablecer el cableado.

Si el controlador entra en `bus off`, reinicia el panel después de corregir el montaje. Para probar únicamente la ESP32, con el USB y la alimentación desconectados retira el transceptor de TX y RX y une los dos GPIO entre sí. Vuelve a alimentar el panel y observa el resultado. Retira el puente sin alimentación antes de reinstalar el transceptor. Esta prueba directa comprueba el controlador y los pines, sin verificar la línea diferencial CANH/CANL. [Prueba de un nodo de Espressif](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/twai.html).
