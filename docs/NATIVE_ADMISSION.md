# Native admission integration

Reward persistence registers queued earning/encounter DTOs and inflight claims with the generic admission manager.
Offline reward delivery takes character/account tickets before native item/mail creation and retains them through
the reward connection pool's commit acknowledgement. A coordinated busy receiver keeps earned rewards pending;
the existing bounded retry path delivers them later. Shutdown unregisters only after callbacks are drained.

Verified in the paired native worldserver/unit_tests build and full 7190-pass suite (158 mandatory; 5479 skipped,
1 disabled). The changed reward translation unit passed no-PCH Werror and official AC codestyle. Client/server
acceptance and live activation are separate operations.
