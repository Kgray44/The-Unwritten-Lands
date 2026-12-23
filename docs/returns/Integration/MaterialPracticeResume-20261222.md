# Practice journal follow-up

Build 181 is pinned to the first playable candidate and does not contain this change. The separate practice journal restores exact crafted item events by replaying the same versioned recipe and validating every parent identity, output and remaining stock. It is not a world save or production inventory. Native UI provides explicit save/restore and loads the current journal on re-entry; receipts use new same-directory filenames and do not overwrite existing receipts. Invalid latest receipts leave current stock unchanged.

Windows MSVC C++20 /W4 /WX standalone test uses two separate processes: save a basket using twig #142, random next twig; restore fresh process and verify source tree #4042, stock is 98 twigs/6 fibers, exact item history, subsequent deterministic recipe, invalid/truncated receipt rejection and exhausted stock. Initial debug test exceeded default stack; moved bounded replay states to heap; default stack then passed. Native save/restore UI compile, actual packaged restart and production game integration remain pending.

The follow-up also lets the player browse all crafted baskets, not only the newest. A separate Windows process selects the earlier basket after reload and verifies twig #142 and its source. The first journal UI compiled successfully under UE5.9/MSVC; final browse addition requires fresh native compile.
