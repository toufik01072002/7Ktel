# 4G data preflight

The `data-preflight` command is a read-only readiness check for the mobile
data path. It combines three independent observations:

- Whether a valid APN profile is stored.
- Whether the production data backend reports itself available.
- Whether an `rmnet0` through `rmnet7` interface can be observed through
  the existing sysfs/network collector.

Use:

```sh
7ktelctl data-preflight
```

The response deliberately reports `preflight=blocked` until all required
conditions are met. An existing rmnet interface is only an observation; it
does not prove a PDP session or Internet connectivity.

This command never activates data, opens modem IPC endpoints, changes an
interface, installs an address, changes routes, or changes DNS. It never
returns APN credentials. The production backend remains fail-closed until
the exact A205W modem data protocol and transport are validated.
