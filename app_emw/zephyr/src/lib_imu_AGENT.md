# ICM-45686

## Schematic

* A 32.768 kHz oscillator is connected to INT2(pin9).
* INT1(pin4) is connected to a X10-21(SODIMM_206)

SPI is using
* SPI_MISO is connected to SDO(pin1)
* SPI_MOSI is connected to SDx(pin14)
* SPI_CLK is connected to SCx(pin23)
* SPI_CS is connected to CSB(pin12)

| SPI signal | Verdin connector | SoM pin |
|---|---|---|
| SPI_1_CLK | X19-1 | SODIMM_196 |
| SPI_1_MISO | X19-2 | SODIMM_198 |
| SPI_1_MOSI | X19-3 | SODIMM_200 |
| SPI_1_CS | X19-4 | SODIMM_202 |

These pins are not connected:
* ASDx(pin2)
* ASCx(pin3)
* OCSB(pin10)
* OSD0(pin11)

## Requirements

* ICM45686_DT_ACCEL_ODR_6400: 6.4kHz
* SPI at 8MHz.
* The IMU should be clocked from the oscillator.

* Once the IMU has been initiated, it should sample continuously.
* After the sample is converted, the IMU signals using INT1.
* The MCU is triggered by INT1 and collects the result using SPI.

## Status: not all requirements are implemented

* Implemented: ODR 6.4 kHz, SPI at 8 MHz, the sensor outputs 'Data Ready' on INT1.
* Missing: The M7 does not use INT1. `lib_imu.cpp` reads a sample every 80 ms by a timer
  (`IMU_SAMPLE_INTERVAL_MS`), so most samples are not read. The comment in `imu::run()` describes what to do.
* Missing: `prj_verdin_imx8mp.overlay` and `lib_imu.cpp` do not configure the external oscillator.

## spi-hold-cs

Links

* app_emw/zephyr/prj_verdin_imx8mp.overlay
  Hold CS across the driver's separate address/data bursts.
* https://docs.zephyrproject.org/latest/build/dts/api/bindings/sensor/invensense%2Cicm45686-spi.html
  spi-hold-cs: In some cases, it is necessary for the controller to manage SPI chip select under software control.

Prompt: May we change the setting of 'spi-hold-cs' so that "Hold CS across the driver's separate address/data bursts." is not required anymore.

Claude: Short answer: No — spi-hold-cs can't replace the GPIO CS here, and it would actually make things worse.
