#!/usr/bin/env python3
"""
FC PICO ROM APU パッチスクリプト (FC_COM_BUF 方式)

【概要】
FC ROM にパッチを当てて、Pico から FC_COM_BUF (ゼロページ $40-$4F) に
送信された APU データを読み取り、NES APU レジスタに書き込む機能を追加する。
これにより WASM-4 ゲームのサウンドを NES APU で再生可能になる。

【問題と解決策】
- APU 非対応の古い FC ROM では、FC_COM_BUF ($40-$4F) がワーク RAM として
  使用されている場合があり、APU コマンドを書き込むとクラッシュする
- 解決策: FC ROM 起動時に Pico へ「APU 対応通知」を送信し、
  Pico 側で m_apuSupported フラグを設定。非対応 ROM では APU コマンドを送信しない

【APU 対応通知の仕組み】
- JSR フック内で $2007 (PPUDATA) に 0x05 を書き込む
- この書き込みは Pico の SM_RECV (PIO) で検出される
- $2007 への書き込みは VRAM を変更するため、毎フレーム行うと画面が壊れる
- そのため、ゼロページ $3F をフラグとして使用し、初回フレームのみ送信する
- 初回フレームで 1 バイトだけ VRAM が変更されるが、実用上問題なし

【データフロー】
1. Pico: WASM-4 tone() / NSF の状態を NES APU レジスタ値に変換
2. Pico: FC_COM_BUF ($40-$4F) に APU データを書き込み
3. FC: 毎フレーム FC_COM_BUF から 16 バイト読み出し
4. FC: マジックバイト (0xA0-0xAF) を確認後、APU レジスタに書き込み

【APU データフォーマット】(FC_COM_BUF $40-$4F、16バイト、固定順序)
  $40 = 0xA0 | writeMask (マジックバイト + 書き込みマスク)
        上位ニブル 0xA: APU コマンド識別
        下位ニブル: 書き込みマスク
          bit 0: $4003 (Pulse1 Freq Hi) を書き込む
          bit 1: $4007 (Pulse2 Freq Hi) を書き込む
          bit 2: $400B (Triangle Freq Hi) を書き込む
          bit 3: $400F (Noise Length) を書き込む
        ※ これらのレジスタは書き込み時に位相リセット/長さカウンタリロードが
          発生するため、NSF が実際に書き込んだフレームのみ FC に送信する
  $41 = $400C 値 (Noise Volume) ※ 上位2ビットが常に0なので 0xFC と衝突しない
  $42 = $400E 値 (Noise Mode/Period)
  $43 = $400F 値 (Noise Length)
  $44 = $4000 値 (Pulse1 Duty/Volume)
  $45 = $4001 値 (Pulse1 Sweep)
  $46 = $4002 値 (Pulse1 Freq Lo)
  $47 = $4003 値 (Pulse1 Freq Hi)
  $48 = $4004 値 (Pulse2 Duty/Volume)
  $49 = $4005 値 (Pulse2 Sweep)
  $4A = $4006 値 (Pulse2 Freq Lo)
  $4B = $4007 値 (Pulse2 Freq Hi)
  $4C = $4008 値 (Triangle Linear)
  $4D = $400A 値 (Triangle Freq Lo)
  $4E = $400B 値 (Triangle Freq Hi)
  $4F = $4015 値 (APU Status/Enable) ※ 最後に書き込むことで確実にチャンネル有効/無効を制御

【通常コマンドとの区別】
  通常コマンド (パレット更新など) では $41 = 0xFC (PF_MAGIC_NO)
  APU コマンドでは $41 = $400C 値 (上位2ビットが常に0なので 0xFC にはならない)
  → ($40 & 0xF0) == 0xA0 かつ $41 != 0xFC で APU コマンドと判定

【パッチ内容】
1. Reset ベクタを新しいハンドラにリダイレクト
   - NES APU を初期化 ($4015, $4017, $4010)
   - 元の Reset ハンドラにジャンプ

2. JSR $9536 (毎フレーム呼ばれる) をフック
   - FC_COM_BUF $40 をチェック
   - 上位ニブルが 0xA なら APU データとして処理
   - 下位ニブルの書き込みマスクに従い、$4003/$4007/$400B/$400F を条件付き書き込み
   - その他の APU レジスタは常に書き込み
"""

import sys
import os

def rom_to_file(addr):
    """ROM アドレス ($8000-$FFFF) をファイルオフセットに変換

    FC PICO の ROM は 32KB (NROM-256 相当) で、
    $8000-$FFFF の範囲がファイルの先頭からマッピングされる。
    iNES ヘッダー (16 バイト) を考慮する必要がある。
    """
    return (addr - 0x8000) + 16  # +16 for iNES header

# パッチを適用する位置 (空き領域)
# $9EC8-$9FFF は元の ROM で未使用領域
APU_CODE_ADDR = 0x9EC8

# フックする JSR 命令のアドレス
# $EDD9 に JSR $9536 がある (PPU データ転送ルーチン呼び出し)
JSR_HOOK_ADDR = 0xEDD9

# 元の JSR ターゲット
ORIGINAL_JSR_TARGET = 0x9536

# 元の Reset ハンドラアドレス
ORIGINAL_RESET = 0xF000

# FC_COM_BUF のゼロページベースアドレス
FC_COM_BUF_ZP = 0x40

# APU マジックバイト (上位ニブルのみ - 下位は書き込みマスク)
# 実際のマジック値は 0xA0 | (writeMask & 0x0F)
APU_MAGIC_NIBBLE = 0xA0

# 通常コマンドのマジックバイト (PF_MAGIC_NO)
# FC_COM_BUF[1] がこの値なら通常コマンド（パレット、属性など）
# APU コマンドではこの位置に $4000 レジスタ値が入るため、0xFC にはならない
PF_MAGIC_NO = 0xFC

# APU 対応通知コマンド
# この値を $2007 に書き込むことで、Pico に「この ROM は APU 対応」と通知
# Pico 側では rp_system.cpp の jobRcvCom() で case 0x05 として処理
APU_NOTIFY_CMD = 0x05

# APU 対応通知フラグのゼロページアドレス
# 初回送信後にインクリメントし、2回目以降の送信をスキップ
APU_NOTIFY_FLAG_ZP = 0x3F

# 前回のレジスタ値を保存するゼロページアドレス
# Pulse, Triangle, Noise の Freq Hi / Length レジスタは条件付き書き込みを使用
# (毎フレーム書き込むと位相リセットによるクリックノイズが発生するため)
#
# Pulse ($4003, $4007): 以下の場合に書き込む
#   - Freq Hi の値が前回と異なる場合
#   - $4000/$4004 が変化し、かつ音量 (下位4ビット) が非ゼロの場合 (新しい音の開始)
# Triangle ($400B): $4008 が変化し、linearCounterReload が非ゼロの場合にリセット
# Noise ($400F): 値が変化した場合のみ書き込む
PREV_4000_ZP = 0x38  # Pulse1 Duty/Volume (前回値)
PREV_4003_ZP = 0x3C  # Pulse1 Freq Hi (前回値)
PREV_4004_ZP = 0x3D  # Pulse2 Duty/Volume (前回値)
PREV_4007_ZP = 0x3E  # Pulse2 Freq Hi (前回値)
PREV_4008_ZP = 0x39  # Triangle Linear Counter (前回値)
PREV_400B_ZP = 0x3A  # Triangle Freq Hi (前回値)
PREV_400F_ZP = 0x3B  # Noise Length (前回値)


def create_apu_code():
    """APU 制御用の 6502 マシンコードを生成

    Returns:
        tuple: (バイト列, new_reset_offset, jsr_hook_offset)
    """
    code = []

    # =============================================
    # 新しい Reset ハンドラ (NES APU 初期化)
    # =============================================
    new_reset_offset = len(code)

    # $4015 (APU Status) = 0x00: 全チャンネル無効化
    code += bytes([0xA9, 0x00])         # LDA #$00
    code += bytes([0x8D, 0x15, 0x40])   # STA $4015

    # 各チャンネルの音量を 0 に設定 (起動時ノイズ防止)
    # $4000 = 0x30: Pulse1 音量=0, 定数モード (LC halt)
    code += bytes([0xA9, 0x30])         # LDA #$30
    code += bytes([0x8D, 0x00, 0x40])   # STA $4000
    # $4004 = 0x30: Pulse2 音量=0, 定数モード (LC halt)
    code += bytes([0x8D, 0x04, 0x40])   # STA $4004
    # $400C = 0x30: Noise 音量=0, 定数モード (LC halt)
    code += bytes([0x8D, 0x0C, 0x40])   # STA $400C
    # $4008 = 0x00: Triangle リニアカウンタ=0 (無音)
    code += bytes([0xA9, 0x00])         # LDA #$00
    code += bytes([0x8D, 0x08, 0x40])   # STA $4008

    # $4017 (Frame Counter) = 0x40: 4ステップモード、IRQ 無効
    code += bytes([0xA9, 0x40])         # LDA #$40
    code += bytes([0x8D, 0x17, 0x40])   # STA $4017

    # $4010 (DMC) = 0x00: DMC チャンネル無効化
    code += bytes([0xA9, 0x00])         # LDA #$00
    code += bytes([0x8D, 0x10, 0x40])   # STA $4010

    # $4015 = 0x0F: Pulse1, Pulse2, Triangle, Noise チャンネル有効化
    code += bytes([0xA9, 0x0F])         # LDA #$0F
    code += bytes([0x8D, 0x15, 0x40])   # STA $4015

    # 前回値トラッキング用のゼロページ変数を初期化 (0xFF = 無効値)
    # Pulse, Triangle, Noise の条件付き書き込みに使用
    code += bytes([0xA9, 0xFF])         # LDA #$FF
    code += bytes([0x85, PREV_4000_ZP]) # STA $38 (prev $4000)
    code += bytes([0x85, PREV_4003_ZP]) # STA $3C (prev $4003)
    code += bytes([0x85, PREV_4004_ZP]) # STA $3D (prev $4004)
    code += bytes([0x85, PREV_4007_ZP]) # STA $3E (prev $4007)
    code += bytes([0x85, PREV_4008_ZP]) # STA $39 (prev $4008)
    code += bytes([0x85, PREV_400B_ZP]) # STA $3A (prev $400B)
    code += bytes([0x85, PREV_400F_ZP]) # STA $3B (prev $400F)

    # 元の Reset ハンドラにジャンプ
    code += bytes([0x4C, ORIGINAL_RESET & 0xFF,
                   (ORIGINAL_RESET >> 8) & 0xFF])  # JMP $F000

    # =============================================
    # JSR フック (APU コマンド処理)
    # =============================================
    jsr_hook_offset = len(code)

    # 元の PPU データ転送ルーチンを呼び出す
    code += bytes([0x20, ORIGINAL_JSR_TARGET & 0xFF,
                   (ORIGINAL_JSR_TARGET >> 8) & 0xFF])  # JSR $9536

    # レジスタを保存 (A, X, Y)
    code += bytes([0x48])                    # PHA
    code += bytes([0x8A])                    # TXA
    code += bytes([0x48])                    # PHA
    code += bytes([0x98])                    # TYA
    code += bytes([0x48])                    # PHA

    # -----------------------------------------
    # APU 対応通知 (初回フレームのみ)
    # -----------------------------------------
    # $3F をフラグとして使用。0 なら未送信、非 0 なら送信済み。
    #
    # $2007 (PPUDATA) への書き込みは Pico の SM_RECV で検出される。
    # ただし、$2007 への書き込みは VRAM を変更するため、
    # 毎フレーム行うと画面が壊れる。そのため初回のみ送信する。

    code += bytes([0xA5, APU_NOTIFY_FLAG_ZP])  # LDA $3F (フラグをチェック)
    code += bytes([0xD0])                       # BNE skip_notify (非0ならスキップ)
    bne_skip_notify = len(code)
    code += bytes([0x00])                       # 分岐オフセット (後で設定)

    # フラグが 0 の場合: APU 対応通知を送信
    code += bytes([0xA9, APU_NOTIFY_CMD])       # LDA #$05
    code += bytes([0x8D, 0x07, 0x20])           # STA $2007 (Pico に通知)
    code += bytes([0xE6, APU_NOTIFY_FLAG_ZP])   # INC $3F (フラグをセット)

    # skip_notify: 分岐先
    skip_notify_offset = len(code)
    code[bne_skip_notify] = skip_notify_offset - bne_skip_notify - 1

    # -----------------------------------------
    # FC_COM_BUF からAPU データを読み出し
    # -----------------------------------------
    # 注: APU コードが大きくなり、BNE/BEQ の相対分岐 (+127 max) を超えるため、
    #     BEQ + JMP パターンを使用する:
    #     - 条件一致 → 短い BEQ で JMP を飛び越えて処理続行
    #     - 条件不一致 → JMP で skip_apu へ

    # $40 (マジックバイト) をチェック
    # マジック形式: 0xA0 | (writeMask & 0x0F)
    # 上位ニブルが 0xA なら APU コマンド
    code += bytes([0xA5, FC_COM_BUF_ZP])     # LDA $40
    code += bytes([0xAA])                    # TAX (マジックバイトを X に保存 - 後で書き込みマスクとして使用)
    code += bytes([0x29, 0xF0])              # AND #$F0 (上位ニブルを取得)
    code += bytes([0xC9, APU_MAGIC_NIBBLE])  # CMP #$A0
    code += bytes([0xF0, 0x03])              # BEQ +3 (一致なら JMP を飛び越える)
    code += bytes([0x4C])                    # JMP skip_apu (不一致)
    jmp_skip1_lo = len(code)
    code += bytes([0x00, 0x00])              # (アドレス後で設定)

    # $41 != 0xFC をチェック (通常コマンドとの区別)
    # 通常コマンドでは FC_COM_BUF[1] = PF_MAGIC_NO (0xFC)
    # APU コマンドでは FC_COM_BUF[1] = $400C レジスタ値 (上位2ビットが常に0なので 0xFC にならない)
    code += bytes([0xA5, FC_COM_BUF_ZP + 1])  # LDA $41
    code += bytes([0xC9, PF_MAGIC_NO])        # CMP #$FC
    code += bytes([0xD0, 0x03])               # BNE +3 (0xFC でなければ JMP を飛び越える)
    code += bytes([0x4C])                     # JMP skip_apu (0xFC = 通常コマンド)
    jmp_skip2_lo = len(code)
    code += bytes([0x00, 0x00])               # (アドレス後で設定)

    # この時点で X レジスタにマジックバイト (0xA0 | writeMask) が保存されている
    # 下位ニブル (writeMask) の各ビット:
    #   bit 0: $4003 を書き込む
    #   bit 1: $4007 を書き込む
    #   bit 2: $400B を書き込む
    #   bit 3: $400F を書き込む

    # マジックバイトが一致: APU データを処理
    # 注: $41 には $400C が入っている (上位2ビットが常に0なので 0xFC と衝突しない)
    #     $4F には $4015 が入っている (最後に書き込むことで確実にチャンネル有効/無効を制御)

    # $41 → $400C (Noise Volume)
    code += bytes([0xA5, FC_COM_BUF_ZP + 1]) # LDA $41
    code += bytes([0x8D, 0x0C, 0x40])        # STA $400C

    # $42 → $400E (Noise Mode/Period)
    code += bytes([0xA5, FC_COM_BUF_ZP + 2]) # LDA $42
    code += bytes([0x8D, 0x0E, 0x40])        # STA $400E

    # $43 → $400F (Noise Length) - 書き込みマスクで制御
    # X レジスタの bit 3 がセットされている場合のみ書き込み
    # (NSF が実際に $400F に書き込んだフレームのみ)
    code += bytes([0x8A])                    # TXA (マジックバイトを A に転送)
    code += bytes([0x29, 0x08])              # AND #$08 (bit 3 をチェック)
    code += bytes([0xF0, 0x05])              # BEQ +5 (bit 3 が 0 ならスキップ)
    code += bytes([0xA5, FC_COM_BUF_ZP + 3]) # LDA $43
    code += bytes([0x8D, 0x0F, 0x40])        # STA $400F

    # $44 → $4000 (Pulse1 Duty/Volume)
    # $4000 が変化し、かつ音量が非ゼロなら prev_4003 をリセット
    # (新しい音を開始する際に $4003 への書き込みが確実に行われるようにする)
    #
    # ロジック:
    #   1. $4000 を常に APU に書き込み
    #   2. 前回値と比較、同じなら終了
    #   3. 前回値を更新
    #   4. 音量 (下位4ビット) が非ゼロなら prev_4003 をリセット
    code += bytes([0xA5, FC_COM_BUF_ZP + 4]) # LDA $44
    code += bytes([0x8D, 0x00, 0x40])        # STA $4000 (常に書き込み)
    code += bytes([0xC5, PREV_4000_ZP])      # CMP $38 (前回の $4000 と比較)
    code += bytes([0xF0, 0x0A])              # BEQ +10 (同じなら終了: 次の10バイトをスキップ)
    code += bytes([0x85, PREV_4000_ZP])      # STA $38 (prev $4000 を更新)
    code += bytes([0x29, 0x0F])              # AND #$0F (音量)
    code += bytes([0xF0, 0x04])              # BEQ +4 (ゼロなら終了)
    code += bytes([0xA9, 0xFF])              # LDA #$FF
    code += bytes([0x85, PREV_4003_ZP])      # STA $3C (prev $4003 をリセット)
    # done_4000: 合流点

    # $45 → $4001 (Pulse1 Sweep)
    code += bytes([0xA5, FC_COM_BUF_ZP + 5]) # LDA $45
    code += bytes([0x8D, 0x01, 0x40])        # STA $4001

    # $46 → $4002 (Pulse1 Freq Lo)
    code += bytes([0xA5, FC_COM_BUF_ZP + 6]) # LDA $46
    code += bytes([0x8D, 0x02, 0x40])        # STA $4002

    # $47 → $4003 (Pulse1 Freq Hi) - 書き込みマスクで制御
    # X レジスタの bit 0 がセットされている場合のみ書き込み
    # (NSF が実際に $4003 に書き込んだフレームのみ)
    code += bytes([0x8A])                    # TXA (マジックバイトを A に転送)
    code += bytes([0x29, 0x01])              # AND #$01 (bit 0 をチェック)
    code += bytes([0xF0, 0x05])              # BEQ +5 (bit 0 が 0 ならスキップ)
    code += bytes([0xA5, FC_COM_BUF_ZP + 7]) # LDA $47
    code += bytes([0x8D, 0x03, 0x40])        # STA $4003

    # $48 → $4004 (Pulse2 Duty/Volume)
    # $4004 が変化し、かつ音量が非ゼロなら prev_4007 をリセット
    # (新しい音を開始する際に $4007 への書き込みが確実に行われるようにする)
    #
    # ロジック:
    #   1. $4004 を常に APU に書き込み
    #   2. 前回値と比較、同じなら終了
    #   3. 前回値を更新
    #   4. 音量 (下位4ビット) が非ゼロなら prev_4007 をリセット
    code += bytes([0xA5, FC_COM_BUF_ZP + 8])  # LDA $48
    code += bytes([0x8D, 0x04, 0x40])         # STA $4004 (常に書き込み)
    code += bytes([0xC5, PREV_4004_ZP])       # CMP $3D (前回の $4004 と比較)
    code += bytes([0xF0, 0x0A])               # BEQ +10 (同じなら終了: 次の10バイトをスキップ)
    code += bytes([0x85, PREV_4004_ZP])       # STA $3D (prev $4004 を更新)
    code += bytes([0x29, 0x0F])               # AND #$0F (音量)
    code += bytes([0xF0, 0x04])               # BEQ +4 (ゼロなら終了)
    code += bytes([0xA9, 0xFF])               # LDA #$FF
    code += bytes([0x85, PREV_4007_ZP])       # STA $3E (prev $4007 をリセット)
    # done_4004: 合流点

    # $49 → $4005 (Pulse2 Sweep)
    code += bytes([0xA5, FC_COM_BUF_ZP + 9])  # LDA $49
    code += bytes([0x8D, 0x05, 0x40])         # STA $4005

    # $4A → $4006 (Pulse2 Freq Lo)
    code += bytes([0xA5, FC_COM_BUF_ZP + 10]) # LDA $4A
    code += bytes([0x8D, 0x06, 0x40])         # STA $4006

    # $4B → $4007 (Pulse2 Freq Hi) - 書き込みマスクで制御
    # X レジスタの bit 1 がセットされている場合のみ書き込み
    # (NSF が実際に $4007 に書き込んだフレームのみ)
    code += bytes([0x8A])                     # TXA (マジックバイトを A に転送)
    code += bytes([0x29, 0x02])               # AND #$02 (bit 1 をチェック)
    code += bytes([0xF0, 0x05])               # BEQ +5 (bit 1 が 0 ならスキップ)
    code += bytes([0xA5, FC_COM_BUF_ZP + 11]) # LDA $4B
    code += bytes([0x8D, 0x07, 0x40])         # STA $4007

    # $4C → $4008 (Triangle Linear)
    # $4008 の値が変更され、かつ linearCounterReload が非ゼロなら prev $400B をリセット
    # これにより、新しい音を開始する際に $400B への書き込みが確実に行われる
    # 同じ $4008 値が毎フレーム来ても prev400B はリセットされない
    #
    # ロジック:
    #   1. $4008 を常に APU に書き込み
    #   2. 前回値と比較、同じなら終了
    #   3. 前回値を更新
    #   4. linearCounterReload が非ゼロなら prev400B をリセット
    code += bytes([0xA5, FC_COM_BUF_ZP + 12]) # LDA $4C
    code += bytes([0x8D, 0x08, 0x40])         # STA $4008 (常に書き込み)
    code += bytes([0xC5, PREV_4008_ZP])       # CMP $39 (前回の $4008 と比較)
    code += bytes([0xF0, 0x0A])               # BEQ +10 (同じなら終了: 次の10バイトをスキップ)
    code += bytes([0x85, PREV_4008_ZP])       # STA $39 (prev $4008 を更新)
    code += bytes([0x29, 0x7F])               # AND #$7F (linearCounterReload)
    code += bytes([0xF0, 0x04])               # BEQ +4 (ゼロなら終了)
    code += bytes([0xA9, 0xFF])               # LDA #$FF
    code += bytes([0x85, PREV_400B_ZP])       # STA $3A (prev $400B をリセット)
    # done_4008: 合流点 (ここに分岐してくる)

    # $4D → $400A (Triangle Freq Lo)
    code += bytes([0xA5, FC_COM_BUF_ZP + 13]) # LDA $4D
    code += bytes([0x8D, 0x0A, 0x40])         # STA $400A

    # $4E → $400B (Triangle Freq Hi) - 書き込みマスクで制御
    # X レジスタの bit 2 がセットされている場合のみ書き込み
    # (NSF が実際に $400B に書き込んだフレームのみ)
    code += bytes([0x8A])                     # TXA (マジックバイトを A に転送)
    code += bytes([0x29, 0x04])               # AND #$04 (bit 2 をチェック)
    code += bytes([0xF0, 0x05])               # BEQ +5 (bit 2 が 0 ならスキップ)
    code += bytes([0xA5, FC_COM_BUF_ZP + 14]) # LDA $4E
    code += bytes([0x8D, 0x0B, 0x40])         # STA $400B

    # $4F → $4015 (APU Status/Enable) - 最後に書き込むことで確実にチャンネル有効/無効を制御
    code += bytes([0xA5, FC_COM_BUF_ZP + 15]) # LDA $4F
    code += bytes([0x8D, 0x15, 0x40])         # STA $4015

    # マジックバイトをクリア (処理済みマーク)
    code += bytes([0xA9, 0x00])              # LDA #$00
    code += bytes([0x85, FC_COM_BUF_ZP])     # STA $40

    # skip_apu: 分岐先 (両方の JMP 命令のアドレスを設定)
    skip_apu_offset = len(code)
    skip_apu_addr = APU_CODE_ADDR + skip_apu_offset
    code[jmp_skip1_lo] = skip_apu_addr & 0xFF
    code[jmp_skip1_lo + 1] = (skip_apu_addr >> 8) & 0xFF
    code[jmp_skip2_lo] = skip_apu_addr & 0xFF
    code[jmp_skip2_lo + 1] = (skip_apu_addr >> 8) & 0xFF

    # -----------------------------------------
    # 処理完了: レジスタ復元
    # -----------------------------------------
    code += bytes([0x68])                    # PLA
    code += bytes([0xA8])                    # TAY
    code += bytes([0x68])                    # PLA
    code += bytes([0xAA])                    # TAX
    code += bytes([0x68])                    # PLA

    # 呼び出し元に戻る
    code += bytes([0x60])                    # RTS

    return bytes(code), new_reset_offset, jsr_hook_offset


def patch_rom(input_path, output_path):
    """ROM ファイルにパッチを適用

    Args:
        input_path: 入力 ROM ファイルパス
        output_path: 出力 ROM ファイルパス

    Returns:
        bool: 成功時 True
    """
    with open(input_path, 'rb') as f:
        rom_data = bytearray(f.read())

    print(f"入力 ROM: {input_path}")
    print(f"ROM サイズ: {len(rom_data)} bytes")

    # APU 制御コードを生成
    apu_code, new_reset_offset, jsr_hook_offset = create_apu_code()

    print(f"APU コードサイズ: {len(apu_code)} bytes")
    print(f"APU コード配置: ${APU_CODE_ADDR:04X}")
    print(f"新 Reset: ${APU_CODE_ADDR + new_reset_offset:04X}")
    print(f"JSR フック: ${APU_CODE_ADDR + jsr_hook_offset:04X}")
    print(f"FC_COM_BUF: ${FC_COM_BUF_ZP:02X}-${FC_COM_BUF_ZP + 15:02X}")

    # APU コードを ROM の空き領域に書き込む
    apu_code_offset = rom_to_file(APU_CODE_ADDR)
    rom_data[apu_code_offset:apu_code_offset + len(apu_code)] = apu_code

    # Reset ベクタ ($FFFC-$FFFD) を新しいハンドラに変更
    new_reset_addr = APU_CODE_ADDR + new_reset_offset
    reset_vector_offset = rom_to_file(0xFFFC)
    old_reset = rom_data[reset_vector_offset] | (rom_data[reset_vector_offset + 1] << 8)
    rom_data[reset_vector_offset] = new_reset_addr & 0xFF
    rom_data[reset_vector_offset + 1] = (new_reset_addr >> 8) & 0xFF
    print(f"Reset ベクタ: ${old_reset:04X} → ${new_reset_addr:04X}")

    # JSR $9536 を JSR (新しいフックハンドラ) に変更
    jsr_offset = rom_to_file(JSR_HOOK_ADDR)
    old_jsr = rom_data[jsr_offset:jsr_offset + 3]
    print(f"元のコード @ ${JSR_HOOK_ADDR:04X}: {old_jsr[0]:02X}{old_jsr[1]:02X}{old_jsr[2]:02X} (20 36 95 であるべき)")

    new_jsr_addr = APU_CODE_ADDR + jsr_hook_offset
    rom_data[jsr_offset] = 0x20  # JSR opcode
    rom_data[jsr_offset + 1] = new_jsr_addr & 0xFF
    rom_data[jsr_offset + 2] = (new_jsr_addr >> 8) & 0xFF
    print(f"JSR @ ${JSR_HOOK_ADDR:04X}: JSR ${ORIGINAL_JSR_TARGET:04X} → JSR ${new_jsr_addr:04X}")

    # パッチ済み ROM を保存
    with open(output_path, 'wb') as f:
        f.write(rom_data)

    print(f"出力 ROM: {output_path}")
    print("パッチ完了!")

    # デバッグ: パッチ部分をダンプ
    print("\n--- パッチ部分のダンプ ---")
    for i in range(0, len(apu_code), 16):
        addr = APU_CODE_ADDR + i
        chunk = apu_code[i:i+16]
        hex_str = ' '.join(f'{b:02X}' for b in chunk)
        print(f"${addr:04X}: {hex_str}")

    return True


def main():
    script_dir = os.path.dirname(os.path.abspath(__file__))
    input_path = os.path.join(script_dir, "rom.nes")
    output_path = os.path.join(script_dir, "rom_apu.nes")

    if len(sys.argv) >= 2:
        input_path = sys.argv[1]
    if len(sys.argv) >= 3:
        output_path = sys.argv[2]

    if not os.path.exists(input_path):
        print(f"エラー: 入力ファイルが見つかりません: {input_path}")
        return 1

    if patch_rom(input_path, output_path):
        return 0
    return 1


if __name__ == "__main__":
    sys.exit(main())
