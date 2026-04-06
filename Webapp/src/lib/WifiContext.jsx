import { createContext } from "preact";
import { useState } from "preact/hooks";

export const WifiContext = createContext();

export function WifiProvider({ children }) {
  const [scans, setScans] = useState([]);
  const [scanning, setScanning] = useState(false);
  const [scanError, setScanError] = useState(null);
  const [lastScanTime, setLastScanTime] = useState(null);

  return (
    <WifiContext.Provider
      value={{
        scans,
        setScans,
        scanning,
        setScanning,
        scanError,
        setScanError,
        lastScanTime,
        setLastScanTime,
      }}
    >
      {children}
    </WifiContext.Provider>
  );
}
