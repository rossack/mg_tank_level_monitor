import { Router } from "preact-router";
import { Nav } from "./components/Nav.jsx";
import { Dashboard } from "./pages/Dashboard.jsx";
import { Settings } from "./pages/Settings.jsx";
import { System } from "./pages/System.jsx";
import { WifiProvider } from "./lib/WifiContext.jsx";
import "./app.css";

export function App() {
  return (
    <div class="app">
      <WifiProvider>
        <Nav />
        <main class="content">
          <Router>
            <Dashboard path="/" />
            <Settings path="/settings" />
            <System path="/system" />
          </Router>
        </main>
        <footer class="footer">Tank Monitor</footer>
      </WifiProvider>
    </div>
  );
}
