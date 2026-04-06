import { Link } from "preact-router/match";
import "./Nav.css";

export function Nav() {
  return (
    <header class="nav">
      <div class="nav__brand">TankMon</div>
      <nav class="nav__links">
        <Link activeClassName="active" href="/">
          Dashboard
        </Link>
        <Link activeClassName="active" href="/settings">
          Settings
        </Link>
        <Link activeClassName="active" href="/system">
          System
        </Link>
      </nav>
    </header>
  );
}
