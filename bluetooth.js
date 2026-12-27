// ============================================================
// JARVIS Bluetooth Helper (Web Bluetooth API for Chrome/Edge)
// ============================================================
window.JarvisBluetooth = (() => {
  let device = null;
  let characteristic = null;

  function isSupported() {
    return typeof navigator !== "undefined" && !!navigator.bluetooth;
  }

  function isConnected() {
    return !!(device && device.gatt && device.gatt.connected);
  }

  function getDeviceName() {
    return device ? (device.name || "Bluetooth Device") : "";
  }

  async function connect() {
    if (!isSupported()) {
      throw new Error("આ બ્રાઉઝરમાં Web Bluetooth સપોર્ટ નથી. Chrome અથવા Edge વાપરો.");
    }
    device = await navigator.bluetooth.requestDevice({
      acceptAllDevices: true,
      optionalServices: ["0000ffe0-0000-1000-8000-00805f9b34fb", "6e400001-b5a3-f393-e0a9-e50e24dcca9e"]
    });
    const server = await device.gatt.connect();
    // Try standard UART/BLE serial services if present
    for (const svcId of ["6e400001-b5a3-f393-e0a9-e50e24dcca9e", "0000ffe0-0000-1000-8000-00805f9b34fb"]) {
      try {
        const service = await server.getPrimaryService(svcId);
        const chars = await service.getCharacteristics();
        const writable = chars.find(c => c.properties.write || c.properties.writeWithoutResponse);
        if (writable) {
          characteristic = writable;
          break;
        }
      } catch {
        // Service not exposed on this device; continue gracefully
      }
    }
    return getDeviceName();
  }

  async function sendCommand(cmd) {
    if (!characteristic) return false;
    const encoder = new TextEncoder();
    await characteristic.writeValue(encoder.encode(cmd + "\n"));
    return true;
  }

  function disconnect() {
    if (device && device.gatt && device.gatt.connected) {
      device.gatt.disconnect();
    }
    device = null;
    characteristic = null;
  }

  return { isSupported, isConnected, getDeviceName, connect, sendCommand, disconnect };
})();
