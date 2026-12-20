# Keil settings

Options for Target (Alt+F7):

| Tab | Setting | Value |
|---|---|---|
| Device | Device | STM32F407VG |
| Target | Arm Compiler | Version 5 (5.06 update 7) |
| Target | Floating Point Hardware | Single Precision |
| C/C++ | Define | `STM32F4XX,HSE_VALUE=8000000` |
| C/C++ | Include Paths | `.;CMSIS\Include;CMSIS\STM32F4xx\Include;FreeRTOS;FreeRTOS\Source\include;FreeRTOS\Source\portable\RVDS\ARM_CM4F` |
| Debug | Use | ST-Link Debugger |
| Debug → Settings → Debug | Port | SW |
| Debug → Settings → Trace | Trace Enable | ticked |
| Debug → Settings → Trace | Core Clock | 168 MHz |
| Debug → Settings → Trace | ITM Stimulus Ports | port 0 enabled |
| Debug → Settings → Flash Download | Reset and Run | ticked |
