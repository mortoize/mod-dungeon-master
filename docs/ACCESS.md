# Dungeon Master account access

DM.Use is RBAC permission 100001. No ordinary accounts are granted access by
migration. Security 2+ bypasses the flag, even with GM mode off.

```
.dm access status
.dm access status ACCOUNT
.dm access grant ACCOUNT --request-id support-1
.dm access revoke ACCOUNT --request-id support-2
.dm access operation OPERATION_ID
```

Own status is private and available without the flag. Explicit account queries
and mutations require a GM; account names and `id:NUMBER` work offline. Remote
mutations require a request ID. `--format json` returns schemaVersion 1 JSON with
string identifiers and UTC dates. SOAP retains its native security-3 gate.
Targets with equal/higher rank are protected. Grants preserve denies; revoke
removes only the current realm's explicit grant, preserving global/inherited
rights and other realms. Module-enabled state and account rights are separate.

Any one eligible human in the original group can sponsor guests; the leader need
not hold DM.Use. A SelfBot with a real active human connection may sponsor, but
fake sessions, disconnected players and permanently removed members cannot.
The original sponsor may be outside the dungeon while remaining connected and
in the original group.

Coverage is required for creating/starting a run, entering/re-entering and
starting a new floor. Losing all coverage lets original participants already
inside finish the current floor and claim earned rewards. It does not grant
another floor or re-entry. Roguelike completion records the earned floor/reward
before ending at the current tier. Status, leaving and earned durable reward
claims remain available without Use permission.

Apply the paired core migrations before startup. Permission-name/ID collisions
fail closed. PB integration uses an optional generic companion-exit callback;
this module has no compile-time dependency on mod-playerbots.
