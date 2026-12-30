# Hướng dẫn Tạo Mod cho GBAlatro

Hệ thống Modding của GBAlatro dùng **Linker Section (`.jokers.*` & `.mods.*`)** kết hợp **thư viện tĩnh (`.a`)** tự nhận diện trong thư mục `mods/*/`.

Điểm mạnh của kiến trúc này:
- **Không cần sửa code engine gốc** để thêm Joker hay modpack mới.
- **Tự cấp ID động & không bao giờ trùng bảng màu (palette):** các lá vanilla luôn giữ nguyên ID `0..52`; lá của nhiều mod khác nhau được linker ghép nối tiếp và cấp palette bank theo con trỏ ROM duy nhất.
- **Bật/tắt & cấu hình trực tiếp trong game (Mods Window):** mỗi modpack đăng ký vào section `.mods.*` sẽ tự xuất hiện trong menu **MODS** (nút tím ở Main Menu), hiển thị phiên bản game hiện tại (`MODS v0.4.0`), hỗ trợ **Mod Config** từng pack (bấm `R`), cảnh báo không chặn khi lệch phiên bản game, lưu cấu hình vào SRAM, và **tắt modpack sẽ trừ toàn bộ lá của pack đó khỏi ngân hàng 256 Joker hoạt động**.
- **An toàn Save/Load:** file save SRAM lưu kèm mã băm FNV-1a của tên Joker, nên thêm/bớt/đổi thứ tự mod không làm lệch lá đang giữ.

---

## 1. Cấu trúc thư mục chuẩn của một Mod

Mỗi mod là **1 thư mục con** nằm trong `mods/`:

```text
mods/
├── README.md
└── <ten_mod>/                       # Ví dụ: mods/vanilla_completed/
    ├── Makefile                     # Copy nguyên từ mods/vanilla_completed/Makefile
    ├── mod_jokers.c                 # Khai báo modpack + code các lá Joker (có thể chia nhiều file .c)
    ├── graphics/                    # Ảnh pixel art .png và file cấu hình .grit đi kèm
    │   ├── <prefix>_<ten_la>.png    # Chuẩn 32x32 (1 lá / file, tối đa 16 màu)
    │   └── <prefix>_<ten_la>.grit   # Nội dung: -gB4 -Mw4 -Mh4 -m! -pn16
    │
    │   # 2 thư mục dưới đây tự sinh khi build (đã nằm trong .gitignore)
    ├── build/                       # File .h, .s, .o tạm do grit & gcc sinh ra
    └── lib/
        └── libmod_<ten_mod>.a       # Thư viện tĩnh của mod (có thể chia sẻ bản đã build)
```

> **Quy tắc đặt tên file ảnh:** Khuyến nghị **1 lá Joker = 1 file `32×32` riêng** đặt theo `<prefix>_<ten_la>.png` (ví dụ `vc_gros_michel.png`, `clown_bozo.png`) — giống chuẩn mới của repo gốc. Prefix riêng đảm bảo tên symbol C do `grit` sinh (`vc_gros_michelTiles`, `vc_gros_michelPal`) không bao giờ trùng với repo gốc hay mod khác, đồng thời mỗi lá được dùng **trọn 15 màu độc lập**.

---

## 2. Tạo Mod mới trong 4 bước

### Bước 1: Tạo thư mục & copy `Makefile`
Tạo thư mục `mods/my_mod/` và `mods/my_mod/graphics/`, sau đó copy nguyên file [vanilla_completed/Makefile](vanilla_completed/Makefile) vào `mods/my_mod/Makefile` (không cần sửa gì trong `Makefile`).

### Bước 2: Chuẩn bị sprite từ Aseprite
1. **Format khuyến nghị (1 lá = 1 file `32×32`):**
   - Mỗi lá Joker nằm trong 1 file PNG `32×32` px riêng (`sheet_idx = 0`), dễ quản lý và dễ chỉnh sửa từng lá trong Aseprite.
   - Hệ thống vẫn hỗ trợ spritesheet nhiều frame ghép ngang (`64×32`, `96×32` với `sheet_idx = 0, 1, ...`) cho trường hợp 1 lá Joker cần đổi hình động bằng `mod_joker_refresh_gfx()` (ví dụ đổi trạng thái thường ↔ biến hình).
2. **Giới hạn màu GBA 4bpp:** mỗi file PNG dùng tối đa **16 màu** = 1 màu trong suốt (`alpha = 0`) + tối đa **15 màu vẽ**.
   - Vì mỗi file PNG có 1 bảng màu riêng được quản lý động qua con trỏ ROM, tách 1 lá / file giúp mỗi Joker được toàn quyền dùng đủ 15 màu mà không phải chia sẻ với lá khác.
3. Tạo file `.grit` cùng tên với mỗi `.png` (ví dụ `my_lucky_pair.png` ↔ `my_lucky_pair.grit`) với đúng 1 dòng nội dung:
   ```text
   -gB4 -Mw4 -Mh4 -m! -pn16
   ```

### Bước 3: Viết `mods/my_mod/mod_jokers.c`

```c
#include "mod_api.h"

// Header do grit tự sinh từ graphics/my_joker.png
#include "my_joker.h"

// 1. Đăng ký Modpack (hiện trong cửa sổ MODS trên Main Menu)
MOD_DEFINE_PACK(
    my_mod,                  // Tên symbol C (không dấu, duy nhất)
    "my_mod",                // ID cố định dùng để băm lưu SRAM
    "My Awesome Mod",        // Tên hiển thị trong Mods Window (nên <= 17 ký tự)
    "YourName",              // Tác giả
    "1.0",                   // Phiên bản
    "Mo ta ngan gon trong 2 dong", // Mô tả hiển thị trong khung chi tiết
    true                     // Mặc định bật ON khi khởi động lần đầu
);

// 2. Hàm in mô tả khi giữ B xem lá bài
MOD_DECLARE_DESC(my_lucky_desc)
{
    (void)joker;
    return mod_print_desc(
        TTE_RED_TAG "+10 " TTE_BLACK_TAG "Mult when playing a " TTE_YELLOW_TAG "Pair",
        dest_rect
    );
}

// 3. Hàm xử lý hiệu ứng Joker
MOD_DECLARE_EFFECT(my_lucky_effect)
{
    (void)joker;
    (void)scored_card;
    MOD_SCORE_ON_EVENT_ONLY(JOKER_EVENT_INDEPENDENT, joker_event);

    if (get_contained_hands()->PAIR)
    {
        JokerEffect* effect = mod_prepare_effect(joker_effect);
        effect->mult = 10;
        return JOKER_EFFECT_FLAG_MULT;
    }

    return JOKER_EFFECT_FLAG_NONE;
}

// 4. Đăng ký lá Joker gắn với modpack `my_mod`
MOD_REGISTER_PACK_JOKER(
    my_mod,                  // Symbol modpack ở bước 1
    my_00_lucky,             // Symbol duy nhất (linker sắp thứ tự theo tên alphabet)
    "Lucky Pair",            // Tên Joker
    COMMON_JOKER,            // Rarity: COMMON_JOKER / UNCOMMON_JOKER / RARE_JOKER / LEGENDARY_JOKER
    5,                       // Giá mua gốc trong Shop ($5)
    my_jokerTiles,           // Mảng tile do grit sinh
    my_jokerPal,             // Bảng màu 16 màu do grit sinh
    0,                       // sheet_idx (0 = khung đầu tiên)
    my_lucky_desc,           // Hàm mô tả
    my_lucky_effect          // Hàm hiệu ứng
);
```

> **Chia mod lớn ra nhiều file `.c`:** Chỉ gọi `MOD_DEFINE_PACK(my_mod, ...)` ở **1 file duy nhất**; ở các file `.c` khác trong cùng mod, khai báo `MOD_EXTERN_PACK(my_mod);` rồi dùng `MOD_REGISTER_PACK_JOKER(my_mod, ...)` bình thường.

### Bước 4: Build & chạy thử trên GBA / mGBA

```bash
# Build bản gốc 100% vanilla (53 lá, 0 mod)
make

# Build kèm tất cả các mod trong thư mục mods/*/
make MODS=all

# Build kèm 1 hoặc nhiều mod chỉ định (cách nhau bằng dấu phẩy)
make MODS=vanilla_completed
make MODS=vanilla_completed,my_mod

# Dọn sạch build tạm của các mod
make clean-mods
```

Nếu dùng Docker trên Windows:
```powershell
docker compose run --rm gbalatro make MODS=all
```
ROM đầu ra nằm tại `build/balatro-gba.gba`.

---

## 3. Quy tắc Font chữ & Mô tả trên GBA (Rất quan trọng!)

### 3.1. Ký tự không có trong font `gbalatro_sys8`
Font chữ của GBAlatro **không có** các ký tự sau (in ra sẽ bị biến thành ký tự lạ `.8`, `.6`...):
- **CẤM DÙNG trong chuỗi hiển thị:** `_` `<` `>` `^` `&` `;` `|`
- **ĐƯỢC DÙNG an toàn:** `A-Z`, `a-z`, `0-9`, khoảng trắng, `\n`, `+`, `-`, `*`, `/`, `:`, `=`, `!`, `?`, `.`, `,`, `(`, `)`, `[`, `]`, `$`, `%`.

### 3.2. Tag màu chữ (`include/graphic_utils.h`)
- `TTE_BLACK_TAG`: chữ đen mặc định trên nền mô tả trắng
- `TTE_RED_TAG`: Mult / XMult / Hearts (`+15`, `X1.5`)
- `TTE_BLUE_TAG`: Chips / Hands (`+8`, `+3`)
- `TTE_YELLOW_TAG`: tiền / tên lá / tên hand / từ khóa `Joker` / Diamonds (`$4`, `King`, `Straight`)
- `TTE_GREEN_TAG`: xác suất (`1 in 6`, `1 in 1000`)
- `TTE_DARK_BLUE_TAG`: Spades
- `TTE_DARK_GREEN_TAG`: Clubs
- `TTE_WHITE_TAG`: chữ trắng trên nền tối (Mods Window, popup)

### 3.3. Giới hạn khung mô tả khi giữ `B`
- Bề rộng khung mô tả là **16 ký tự/dòng**, chiều cao tối đa **7 dòng** (nên giữ trong **≤ 6 dòng** để khung 9-patch đẹp và không tràn).
- Nếu dùng `snprintf` in giá trị động (`(Currently +X Mult)`), khai báo buffer đủ rộng (vd. `char desc[256];`) để tránh cảnh báo `-Werror=format-truncation` do các tag màu `#{cx:0xA000}` dài 11 ký tự.

---

## 4. Tra cứu API Modding (`include/mod_api.h`)

### 4.1. Macro đăng ký
| Macro | Công dụng |
|---|---|
| `MOD_DEFINE_PACK(sym, id, name, author, ver, desc, default_on)` | Định nghĩa modpack nhắm đúng phiên bản game hiện tại (`GBALATRO_GAME_VERSION`), không có config |
| `MOD_DEFINE_PACK_EX(sym, id, name, author, ver, desc, default_on, target_ver, cfg_arr, cfg_cnt, on_run_reset)` | Bản mở rộng: chỉ định rõ phiên bản game mục tiêu, bảng tùy chọn **Mod Config** (tối đa 8 mục), và callback `on_run_reset` |
| `MOD_CONFIG_OPTION_BOOL(key, label, desc, default_bool)` | Khai báo tùy chọn bật/tắt (`OFF` / `ON`) trong mảng `ModConfigOption[]` |
| `MOD_CONFIG_OPTION_INT(key, label, desc, def, min, max, step)` | Khai báo tùy chọn số nguyên `[min..max]` tăng/giảm theo `step` |
| `MOD_CONFIG_OPTION_CHOICE(key, label, desc, default_idx, labels_arr)` | Khai báo tùy chọn danh sách chuỗi (vd. `{"1 in 6", "1 in 4", "1 in 8", "Never"}`) |
| `MOD_EXTERN_PACK(sym)` | Tham chiếu modpack định nghĩa ở file `.c` khác |
| `MOD_REGISTER_PACK_JOKER(pack, sym, name, rarity, price, tiles, pal, idx, desc, eff)` | Đăng ký Joker roll được trong Shop, gắn vào `pack` |
| `MOD_REGISTER_PACK_JOKER_EX(pack, sym, name, rarity, price, is_dyn, rollable, tiles, pal, idx, desc, eff)` | Bản mở rộng: cho phép `rollable = false` (như Cavendish) hoặc `is_dyn = true` (như Misprint) |
| `MOD_JOKER_INFO(sym)` | Lấy con trỏ `const JokerInfo*` của 1 lá trong cùng file (dùng với `mod_find_joker_id_by_info`) |

### 4.2. Các sự kiện `enum JokerEvent`
| Event | Thời điểm kích hoạt | `scored_card` |
|---|---|---|
| `JOKER_EVENT_ON_JOKER_CREATED` | Ngay khi khởi tạo `Joker*` (dùng set `persistent_state` ban đầu, vd. `10` = `X1.0`) | `NULL` |
| `JOKER_EVENT_ON_JOKER_ACQUIRED` | Khi thêm vào danh sách Joker đang giữ (mua, load save, nhân bản) | `NULL` |
| `JOKER_EVENT_ON_JOKER_REMOVED` | Khi bị gỡ khỏi danh sách đang giữ (bán, nổ, bị hủy, reset run) | `NULL` |
| `JOKER_EVENT_ON_JOKER_SOLD` | Ngay sau khi người chơi bán lá này (ô Joker đã trống → đủ chỗ nhân bản như Invisible Joker) | `NULL` |
| `JOKER_EVENT_ON_BLIND_SELECTED` | Khi bắt đầu Blind mới (trước khi rút bài: Burglar, Madness...) | `NULL` |
| `JOKER_EVENT_ON_HAND_PLAYED` | Ngay khi đánh tay bài, trước khi chấm từng lá (Green Joker, Square, Runner, Obelisk...) | `NULL` |
| `JOKER_EVENT_ON_CARD_SCORED` | Khi từng lá bài đánh ra được chấm điểm (Wee Joker, Sinful...) | Lá đang chấm |
| `JOKER_EVENT_ON_CARD_SCORED_END` | Ngay sau khi 1 lá đánh xong hiệu ứng (retrigger bài đánh) | Lá vừa chấm |
| `JOKER_EVENT_ON_CARD_HELD` | Khi duyệt từng lá bài còn cầm trên tay (Baron, Shoot the Moon...) | Lá cầm trên tay |
| `JOKER_EVENT_ON_CARD_HELD_END` | Sau khi 1 lá cầm trên tay chấm xong (retrigger held-in-hand như Mime) | Lá cầm trên tay |
| `JOKER_EVENT_INDEPENDENT` | Pha cộng điểm độc lập của Joker (sau bài đánh & bài cầm) | `NULL` |
| `JOKER_EVENT_ON_HAND_SCORED_END` | Sau khi cả tay bài tính điểm xong (Seltzer...) | `NULL` |
| `JOKER_EVENT_ON_HAND_DISCARDED` | Bắn 1 lần mỗi lượt bấm Discard (Green Joker `-1 Mult`) | `NULL` |
| `JOKER_EVENT_ON_CARD_DISCARDED` | Bắn cho từng lá bài bị Discard (Hit the Road với mỗi lá Jack) | Lá bị bỏ |
| `JOKER_EVENT_ON_ROUND_END` | Cuối round trước bảng Cash Out (Golden Joker `+$4`, Gros Michel/Cavendish, Invisible, Hit the Road reset) | `NULL` |
| `JOKER_EVENT_ON_SHOP_REROLL` | Khi bấm Reroll trong Shop (Flash Card `+2 Mult`) | `NULL` |

### 4.3. Cờ trả về `JOKER_EFFECT_FLAG_*`
Có thể ghép nhiều cờ bằng toán tử `|` sau khi chuẩn bị `JokerEffect* effect = mod_prepare_effect(joker_effect);`:
- `JOKER_EFFECT_FLAG_CHIPS` → dùng `effect->chips` (`+N` xanh dương)
- `JOKER_EFFECT_FLAG_MULT` → dùng `effect->mult` (`+N` đỏ)
- `JOKER_EFFECT_FLAG_XMULT` → dùng `effect->xmult` (`XN` đỏ, số nguyên)
- `JOKER_EFFECT_FLAG_XMULT_TENTHS` → dùng `effect->xmult_tenths` (**số thập phân theo phần mười**, vd. `15` = `X1.5`, `12` = `X1.2`, `25` = `X2.5`; tự chống tràn 32-bit và tự format `"X1.5"` / `"X2"`)
- `JOKER_EFFECT_FLAG_MONEY` → dùng `effect->money` (ở `ON_ROUND_END` tự cộng vào dòng `Jokers` trên bảng Cash Out)
- `JOKER_EFFECT_FLAG_RETRIGGER` → đặt `effect->retrigger = true`
- `JOKER_EFFECT_FLAG_EXPIRE` → đặt `effect->expire = true` (kích hoạt hiệu ứng tự hủy lá bài)
- `JOKER_EFFECT_FLAG_MESSAGE` → đặt `effect->message = "..."` (chuỗi ngắn ≤ 10 ký tự như `"+1 Mult"`, `"Again!"`, `"Extinct!"`, `"Safe!"`, `"Reset!"`)

### 4.4. Hàm tiện ích trong `mod_api.h`
- **Lưu trạng thái bền vững qua Save/Load:** dùng `joker->persistent_state` (`s32`, tự động được `save_game()`/`load_game()` lưu vào SRAM). Trạng thái tạm trong 1 tay bài dùng `joker->scoring_state`.
- **An toàn với Blueprint / Brainstorm:** các lá tăng chỉ số vĩnh viễn hoặc phá hủy Joker phải kiểm tra `if (mod_is_copy_joker(joker)) return JOKER_EFFECT_FLAG_NONE;` ở sự kiện scale/destroy để Blueprint chỉ copy chỉ số cộng điểm chứ không scale/phá gấp đôi.
- **RNG có seed:** luôn dùng `rng_get_u32(RNG_SEQ_MOD_JOKERS)` (tuyệt đối không gọi `rand()`/`random()`).
- **Quản lý pool Shop theo run:**
  - `mod_unlock_joker_in_shop(id)`: mở khóa lá có `rollable_in_shop = false` cho phần còn lại của run (tự khóa lại khi New Run).
  - `mod_ban_joker_in_shop(id)`: cấm lá xuất hiện lại trong Shop suốt phần còn lại của run (tự mở lại khi New Run).
  - `mod_add_allow_duplicates_source(+1 / -1)`: cho phép roll trùng Joker (Showman).
- **Hiệu ứng thụ động & thao tác Joker:**
  - `mod_add_hand_size_bonus(+1 / -1)`: đổi hand size nền (không bị Juggle Tag reset đè cuối round).
  - `mod_add_smeared_suits_source(+1 / -1)` & `mod_card_suits_match(a, b)`: gộp chất đỏ/đen (Smeared Joker).
  - `mod_destroy_random_other_joker(joker, RNG_SEQ_MOD_JOKERS)`: phá hủy 1 Joker ngẫu nhiên khác (Madness).
  - `mod_duplicate_random_other_joker(joker, RNG_SEQ_MOD_JOKERS)`: nhân bản 1 Joker ngẫu nhiên khác nếu còn slot (Invisible Joker).
  - `mod_joker_refresh_gfx(joker_object, new_sheet_idx)`: đổi sprite động giữa chừng cho lá có nhiều trạng thái.
- **Thông tin tay bài trong round:**
  - `mod_get_round_hand_played_count(hand_type)`: số lần hand đó đã đánh trong round hiện tại (Card Sharp).
  - `mod_was_played_hand_most_played()`: kiểm tra hand vừa đánh có phải tay nhiều nhất *trước khi cộng lượt* hay không (Obelisk).
  - `mod_did_held_card_trigger()`: kiểm tra lá cầm trên tay hiện tại có vừa kích hoạt hiệu ứng held-in-hand nào không (Mime).

---

## 5. Mod Config & Kiểm tra Phiên bản Game

### 5.1. Thêm trang Config cho Modpack (tối đa 8 tùy chọn / mod)
Mọi modpack khai báo qua `MOD_DEFINE_PACK_EX(...)` kèm mảng `ModConfigOption` sẽ tự động hiện gợi ý **`R:Cfg`** (xanh lá) trong Mods Window. Khi người chơi bấm **`R`**:
- Dùng **Lên / Xuống** để chọn tùy chọn (cuộn mượt khi > 4 dòng).
- Dùng **Trái / Phải** hoặc **`A`** để đổi giá trị (`[ON]`/`[OFF]`, số nguyên, hoặc xoay vòng danh sách nhãn).
- Chọn **Back** (hoặc bấm `B`) quay lại danh sách modpack; chọn **Reset** để khôi phục mặc định cho mod đó.
- Bấm **Save** ở Mods Window để áp dụng ngay & lưu toàn bộ config xuống **SRAM (`0x400`)**; bấm **Cancel** để hủy mọi thay đổi chưa lưu.

Ví dụ ngắn đọc config trong code mod:
```c
static const char* const ODDS_LABELS[] = {"1 in 6", "1 in 4", "Never"};

static const ModConfigOption my_cfg[] = {
    MOD_CONFIG_OPTION_CHOICE("odds", "Banana Odds", "Extinct chance at round end", 0, ODDS_LABELS),
    MOD_CONFIG_OPTION_BOOL("safe", "Madness Safe", "Keep Jokers when Madness scales", false),
};

MOD_DEFINE_PACK_EX(
    my_mod, "my_mod", "My Mod", "Bin", "1.0", "Demo config",
    true, GBALATRO_GAME_VERSION, my_cfg, 2, NULL
);

// Đọc trong hiệu ứng Joker hoặc callback on_run_reset:
s8 odds_idx = mod_get_cfg_int(MOD_PACK_REF(my_mod), 0);
bool is_safe = mod_get_cfg_bool(MOD_PACK_REF(my_mod), 1);
```

### 5.2. Kiểm tra tương thích phiên bản Game (Cảnh báo nhẹ, vẫn chơi bình thường)
- Phiên bản game hiện tại được định nghĩa trong `include/version.h` (`GBALATRO_GAME_VERSION` = `GBALATRO_MAKE_VERSION(0, 4, 0)`, chuỗi `"0.4.0"`) và phiên bản API là `GBALATRO_MOD_API_VERSION`.
- Mỗi modpack ghi sẵn `.target_game_version` (mặc định là `GBALATRO_GAME_VERSION` lúc biên dịch, hoặc tác giả tự ghi bằng `GBALATRO_MAKE_VERSION(0, 3, 0)`) và `.mod_api_version`.
- Trong **Mods Window**, engine tự đối chiếu không chặn:
  - **Khớp phiên bản:** hiện bình thường `[ON ]` / `[OFF]`.
  - **Mod cũ hơn bản game hiện tại (`MOD_COMPAT_OUTDATED`):** hiện badge vàng `[ON!]` / `[OF!]` và dòng cảnh báo vàng `! For v0.3.0 (v0.4.0) / Older target. Still runs`.
  - **Mod nhắm bản game mới hơn ROM (`MOD_COMPAT_NEWER_GAME`):** hiện badge vàng `[ON!]` / `[OF!]` và dòng cảnh báo đỏ `! Needs v0.5.0 (v0.4.0) / Newer target. Still runs`.
- **Quan trọng:** Mọi cảnh báo chỉ mang tính thông báo — người chơi vẫn bật/tắt, chỉnh config và chơi mod bình thường!

---

## 6. Phân phối Mod dạng file `.a` đã build sẵn

Nếu muốn chia sẻ mod mà người nhận không cần cài bộ tool art (`grit` / ảnh gốc):
1. Build mod: `make MODS=my_mod` → thu được `mods/my_mod/lib/libmod_my_mod.a`.
2. Người dùng chỉ cần đặt đúng file đó vào `mods/my_mod/lib/libmod_my_mod.a` (kể cả không có `Makefile` hay `.c`) và chạy `make MODS=all` — root `Makefile` tự nhận diện và link thẳng file `.a` vào ROM.

---

## 7. Tham khảo thực tế

Xem bản cài đặt hoàn chỉnh của **21 lá Joker** (đủ mọi dạng cơ chế: cộng tiền cuối round, xác suất nổ mở khóa lá khác, XMult thập phân, retrigger bài cầm trên tay, passive đổi luật chất/hand size/shop duplicate, scaling theo hand/discard/reroll, phá & nhân bản Joker) tại:
- [mods/vanilla_completed/mod_jokers.c](vanilla_completed/mod_jokers.c)
- [mods/vanilla_completed/Makefile](vanilla_completed/Makefile)
