# Panel alfanumérico CAN

ESP32-S3 Super Mini con GPIO6 a TX y GPIO7 a RX del módulo SN65HVD230. Conecta GND común y CANH/CANL al bus. La matriz NeoPixel GRB 8×8 recibe datos por GPIO4 (DIN), con filas lineales, giro de 180° y brillo 32/255.

PlatformIO utiliza el perfil esp32-s3-devkitc-1 con flash de 4 MB y consola USB CDC. GPIO5 (SWF) queda reservado sin función.

## Dirección CAN por DIP

Reinicia el panel después de cambiar los interruptores. Al arrancar, el firmware lee GPIO8–11 con resistencias internas de pull-up y muestra el ID en la consola a 115200 baudios. ON conecta a GND. Suma a 0x100 los valores de los DIP activos (1, 2, 4 y 8 respectivamente).

| DIP 1 (GPIO8) | DIP 2 (GPIO9) | DIP 3 (GPIO10) | DIP 4 (GPIO11) | ID CAN |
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
| I30 | 49 33 30 | Flecha izquierda con velocidad |
| Apagado | 41 70 61 67 61 64 6F | Panel en blanco |

Admite letras sin distinguir mayúsculas, números de 0 a 199 sin ceros iniciales, direcciones I/D/R seguidas de una velocidad de 0 a 90 en decenas y códigos FF10A, FF10B (intermitente) y FF11A. Una R sola muestra la letra.

Arranca apagado. Una trama vacía o desconocida del ID configurado borra la pantalla. Si cesan las tramas, conserva la última indicación hasta reiniciar.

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
