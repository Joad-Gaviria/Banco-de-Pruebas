# Diagnóstico: Problema de Reconocimiento USB como Puerto COM en Windows

## Resumen del Problema
Windows no reconoce el STM32H723 como puerto COM (COM serial virtual) cuando se conecta por USB, aunque el dispositivo debe aparecer como "STM32 Virtual ComPort".

## Causas Identificadas

### 1. **PROBLEMA PRINCIPAL: Falta del Interface Association Descriptor (IAD)** ⚠️
   
   **Ubicación del problema:** [Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Src/usbd_cdc.c](Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Src/usbd_cdc.c)
   
   **Descripción:**
   - El descriptor de configuración define 2 interfaces (como es correcto para CDC), pero **falta el IAD (Interface Association Descriptor)** al inicio
   - Sin el IAD, Windows no interpreta correctamente que las dos interfaces pertenecen al mismo dispositivo lógico
   - Esto previene que Windows cree un puerto COM virtual
   
   **Qué es el IAD:**
   - Es un descriptor especial que le indica a Windows que múltiples interfaces conforman un único dispositivo lógico
   - Es **obligatorio** en dispositivos CDC compuestos según la especificación USB
   - Debe colocarse **ANTES** de la primera interfaz en el descriptor de configuración
   
   **Valores correctos del IAD:**
   ```
   bLength:              0x08
   bDescriptorType:      0x0B (Interface Association)
   bFirstInterface:      0x00 (Primera interfaz, la de control)
   bInterfaceCount:      0x02 (Dos interfaces: control + datos)
   bFunctionClass:       0xEF (Miscellaneous Device Class)
   bFunctionSubClass:    0x02 (Common Class)
   bFunctionProtocol:    0x01 (Interface Association Protocol)
   iFunction:            0x00 (Sin string descriptor)
   ```

### 2. **Configuración correcta del Descriptor de Dispositivo** ✓
   
   **Ubicación:** [USB_DEVICE/App/usbd_desc.c](USB_DEVICE/App/usbd_desc.c) línea 64-72
   
   - bDeviceClass: 0x02 (Communications) ✓
   - bDeviceSubClass: 0x02 ✓  
   - bDeviceProtocol: 0x00 ✓
   - VID: 1155 (0x483 - STMicroelectronics) ✓
   - PID: 22336 (0x5740) ✓

### 3. **Configuración de Interfaces** ✓
   
   **Control Interface (Interface 0):**
   - bInterfaceClass: 0x02 (Communications Interface Class) ✓
   - bInterfaceSubClass: 0x02 (Abstract Control Model) ✓
   - bInterfaceProtocol: 0x01 (AT commands) ✓
   - 1 endpoint (Interrupt IN para comandos) ✓

   **Data Interface (Interface 1):**
   - bInterfaceClass: 0x0A (CDC Data) ✓
   - 2 endpoints (Bulk IN + Bulk OUT) ✓

### 4. **Inicialización USB en main.c** ✓
   
   - Se llama `MX_USB_DEVICE_Init()` correctamente
   - Se registra la clase CDC
   - Se registra la interfaz CDC
   - Se habilita el detector de voltaje USB

### 5. **Configuración de la Clase CDC** ✓
   
   - Buffers de transmisión/recepción configurados (2048 bytes)
   - Control callbacks implementados
   - Transmisión por USB funcional

---

## Síntomas Observados
- El dispositivo se conecta pero **aparece como "Unknown Device"** o sin información
- No aparece en "Puertos (COM y LPT)" del Administrador de dispositivos
- Puede aparecer en "Otros dispositivos" sin driver adecuado
- La comunicación USB podría funcionar parcialmente pero sin puerto COM

---

## Solución Recomendada

### Opción 1: Agregar el IAD al descriptor de configuración (RECOMENDADO)
Modificar [Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Src/usbd_cdc.c](Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Src/usbd_cdc.c) y agregar el IAD ANTES del primer interface descriptor.

**Estructura del descriptor modificado:**
```
Configuration Descriptor (0x09 bytes)
    ↓
Interface Association Descriptor (0x08 bytes)  ← FALTA ESTO
    ↓
Interface 0 (Control)
    ↓
Functional Descriptors (Header, Call Mgmt, ACM, Union)
    ↓
Endpoint (INT)
    ↓
Interface 1 (Data)
    ↓
Endpoints (Bulk IN, Bulk OUT)
```

### Opción 2: Usar una configuración alternativa
- Algunos microcontroladores permiten usar un dispositivo CDC simplificado sin la segunda interfaz
- Requeriría cambios más significativos

---

## Archivos Involucrados

1. **[Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Src/usbd_cdc.c](Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Src/usbd_cdc.c)**
   - Definen `USBD_CDC_CfgDesc` - debe incluir el IAD
   - Línea ~260: "bNumInterfaces: 2 interfaces" - confirma que se esperan 2 interfaces
   - PROBLEMA: No hay IAD antes de la primera interfaz

2. **[USB_DEVICE/App/usbd_desc.c](USB_DEVICE/App/usbd_desc.c)**
   - Descriptores personalizados del dispositivo
   - VID/PID configurados correctamente
   - Strings del producto y fabricante

3. **[USB_DEVICE/App/usb_device.c](USB_DEVICE/App/usb_device.c)**
   - Inicialización del USB (todo correcto)

4. **[USB_DEVICE/App/usbd_cdc_if.c](USB_DEVICE/App/usbd_cdc_if.c)**
   - Interfaz CDC de aplicación (todo correcto)

---

## Verificación Adicional Recomendada

1. **En Windows:** 
   - Abrir "Administrador de dispositivos"
   - Conectar el STM32
   - Ver si aparece bajo "Otros dispositivos" con icono de error ⚠️
   - Si es así, es casi seguro que es por el falta del IAD

2. **En el código:**
   - Verificar que el firmware se compila y flasha correctamente
   - Verificar que los endpoints estén correctamente configurados
   - Probar con un analizador USB (Wireshark con extensión USB) para capturar los descriptores

3. **Alternativa rápida de prueba:**
   - Descargar un proyecto STM32H7 CDC de ejemplo de ST (STM32CubeMX genera uno correcto)
   - Comparar los descriptores USB con el proyecto actual

---

## Referencias
- USB CDC Specification: https://www.usb.org/sites/default/files/CDC1.2_WMC1.1_012011.pdf
- Interface Association Descriptor: USB 2.0 spec Sections 9.6.3 and 4.4.5
- ST Application Note: AN3062 - CDC Implementation in STM32 Microcontrollers

