# 09-3 사운드 5종(먹기, 눕기, 변신 "음매", 버튼 클릭, 원룸 배경음악)의 WAV 음원을 합성해 Content/Audio로 가져오고,
# 사운드 데이터 에셋(DA_ELB_SoundConfig)을 만들어 BP_ELB_GameMode의 Sound Config에 연결한다.
# 기본 실행은 변경 없이 작업 대상만 출력하는 미리보기다.
# 정식 빌드 후 에디터를 닫고 아래처럼 --apply로 적용한다:
#   UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="<이 파일 경로> --apply" -unattended -nosplash -nullrhi

import array
import math
import os
import random
import sys
import wave

import unreal as ue

APPLY = "--apply" in sys.argv[1:] or "--apply" in " ".join(sys.argv)
REBUILD = "--rebuild" in sys.argv[1:] or "--rebuild" in " ".join(sys.argv)
NEW_ONLY = "--new-only" in sys.argv[1:] or "--new-only" in " ".join(sys.argv)
QUIT = "--quit" in sys.argv[1:] or "--quit" in " ".join(sys.argv)

SAMPLE_RATE = 44100
PROJECT_DIR = ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())
RAW_AUDIO_DIR = os.path.join(PROJECT_DIR, "Data", "Audio")
AUDIO_ASSET_DIR = "/Game/Audio"
SOUND_CONFIG_PATH = f"{AUDIO_ASSET_DIR}/DA_ELB_SoundConfig"
GAME_MODE_BP = "/Game/Blueprints/BP_ELB_GameMode"


def log(msg):
    ue.log(f"[09-3] {msg}")


def clamp_sample(val):
    v = max(-0.98, min(0.98, val))
    return int(v * 32767.0)


def write_wav(filepath, samples):
    os.makedirs(os.path.dirname(filepath), exist_ok=True)
    # 앞뒤 3ms 부드러운 페이드로 재생 시작·종료 팝 노이즈를 없앤다.
    fade_n = min(int(0.003 * SAMPLE_RATE), len(samples) // 8)
    for i in range(fade_n):
        g = i / float(max(1, fade_n))
        samples[i] *= g
        samples[-1 - i] *= g
    pcm = array.array("h", (clamp_sample(s) for s in samples))
    with wave.open(filepath, "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(SAMPLE_RATE)
        wf.writeframes(pcm.tobytes())


def biquad_bandpass(samples, freq, q):
    # 2차 공명 대역통과 필터(포먼트·질감 합성용)
    out = [0.0] * len(samples)
    w0 = 2.0 * math.pi * max(40.0, min(SAMPLE_RATE * 0.45, freq)) / SAMPLE_RATE
    alpha = math.sin(w0) / (2.0 * max(0.2, q))
    b0 = alpha
    b1 = 0.0
    b2 = -alpha
    a0 = 1.0 + alpha
    a1 = -2.0 * math.cos(w0)
    a2 = 1.0 - alpha
    b0 /= a0
    b2 /= a0
    a1 /= a0
    a2 /= a0
    x1 = x2 = y1 = y2 = 0.0
    for i, x0 in enumerate(samples):
        y0 = b0 * x0 + b2 * x2 - a1 * y1 - a2 * y2
        out[i] = y0
        x2, x1 = x1, x0
        y2, y1 = y1, y0
    return out


def synth_eat():
    # 경쾌한 두 번 베어 물기("냠냠!") 사운드 (~0.40s)
    dur = 0.40
    n = int(dur * SAMPLE_RATE)
    rng = random.Random(90301)
    noise = [rng.uniform(-1.0, 1.0) for _ in range(n)]
    crunch = biquad_bandpass(noise, 1350.0, 2.2)
    samples = [0.0] * n
    bites = [(0.01, 0.13, 330.0, 495.0), (0.17, 0.14, 392.0, 587.0)]
    for i in range(n):
        t = i / float(SAMPLE_RATE)
        val = 0.0
        for b_start, b_len, f0, f1 in bites:
            dt = t - b_start
            if 0.0 <= dt < b_len:
                u = dt / b_len
                env = math.sin(min(1.0, u * 6.0) * math.pi * 0.5) * math.exp(-u * 5.2)
                freq = f0 + (f1 - f0) * min(1.0, u * 2.5)
                pop = math.sin(2.0 * math.pi * freq * dt) + 0.35 * math.sin(4.0 * math.pi * freq * dt)
                val += env * (0.48 * pop + 0.65 * crunch[i])
        samples[i] = val * 0.72
    return samples


def synth_chew():
    # 우물우물 씹는 소리: 낮은 입안 울림과 짧은 바삭임을 세 번 반복한다 (~0.76s, 먹는 동작 0.8초 안에 끝남)
    dur = 0.76
    n = int(dur * SAMPLE_RATE)
    rng = random.Random(101301)
    noise = [rng.uniform(-1.0, 1.0) for _ in range(n)]
    crisp = biquad_bandpass(noise, 2100.0, 1.4)
    mouth = biquad_bandpass(noise, 520.0, 2.6)
    samples = [0.0] * n
    for k, start in enumerate((0.02, 0.26, 0.50)):
        for i in range(int(0.22 * SAMPLE_RATE)):
            idx = int(start * SAMPLE_RATE) + i
            if idx >= n:
                break
            dt = i / float(SAMPLE_RATE)
            close = math.exp(-((dt - 0.035) / 0.022) ** 2)
            squish = math.exp(-((dt - 0.115) / 0.045) ** 2)
            hum = math.sin(2.0 * math.pi * (150.0 - 12.0 * k) * dt) * math.exp(-dt * 13.0)
            samples[idx] += (0.95 - 0.12 * k) * (0.62 * close * crisp[idx] + 1.25 * squish * mouth[idx] + 0.16 * hum)
    return samples


def synth_lie_down():
    # 폭신한 침구 쿠션 소리("푹~")와 나른하게 내려가는 화음 (~0.56s)
    dur = 0.56
    n = int(dur * SAMPLE_RATE)
    rng = random.Random(90302)
    noise = [rng.uniform(-1.0, 1.0) for _ in range(n)]
    fabric = biquad_bandpass(noise, 460.0, 1.1)
    samples = [0.0] * n
    for i in range(n):
        t = i / float(SAMPLE_RATE)
        thump_env = math.exp(-t * 14.0) * min(1.0, t / 0.012)
        thump_phase = 2.0 * math.pi * (155.0 * t - 42.0 * t * t)
        thump = thump_env * math.sin(thump_phase) * 0.55

        puff_env = math.sin(min(1.0, t / 0.06) * math.pi * 0.5) * math.exp(-t * 6.5)
        puff = puff_env * fabric[i] * 0.65

        # 나른한 일렉트릭 피아노 2화음(G4 + B3 -> D4 + F#3 느낌의 포근한 여운)
        sigh_env = math.sin(min(1.0, t / 0.04) * math.pi * 0.5) * math.exp(-t * 4.4)
        glide = 1.0 - 0.12 * min(1.0, t / 0.35)
        chord = (
            0.55 * math.sin(2.0 * math.pi * 392.0 * glide * t)
            + 0.45 * math.sin(2.0 * math.pi * 293.66 * glide * t)
        )
        samples[i] = (thump + puff + 0.28 * sigh_env * chord) * 0.80
    return samples


def synth_transform_moo():
    # 익살스러운 성도 포먼트 합성 소 울음("음~매애~~!") + 변신 차임 (~1.32s)
    dur = 1.32
    n = int(dur * SAMPLE_RATE)
    glottal = [0.0] * n
    phase = 0.0
    for i in range(n):
        t = i / float(SAMPLE_RATE)
        # 피치 윤곽: 닫힌 입 "음~"(130Hz) -> "매애~~" 상승(172Hz) 후 자연스러운 하강(138Hz)
        if t < 0.28:
            f0 = 128.0 + 10.0 * (t / 0.28)
        elif t < 0.58:
            u = (t - 0.28) / 0.30
            f0 = 138.0 + 34.0 * math.sin(u * math.pi * 0.5)
        else:
            u = (t - 0.58) / (dur - 0.58)
            f0 = 172.0 - 36.0 * u
        f0 += 4.2 * math.sin(2.0 * math.pi * 5.6 * t) * min(1.0, t / 0.25)
        phase += f0 / float(SAMPLE_RATE)

        # 성대 배음 급수(1~14배음)
        s = 0.0
        for k in range(1, 15):
            s += math.sin(2.0 * math.pi * k * phase) / (k ** 1.12)
        env = min(1.0, t / 0.06) * min(1.0, (dur - t) / 0.22)
        glottal[i] = s * env * 0.32

    # 닫힌 비음("음~") 공명과 열린 모음("매/무~") 공명을 시간에 따라 블렌딩한다.
    nasal = biquad_bandpass(glottal, 275.0, 4.2)
    open_f1 = biquad_bandpass(glottal, 470.0, 3.6)
    open_f2 = biquad_bandpass(glottal, 1140.0, 4.5)
    open_f3 = biquad_bandpass(glottal, 2350.0, 5.5)

    samples = [0.0] * n
    chime_freqs = (523.25, 659.25, 783.99, 1046.50)
    for i in range(n):
        t = i / float(SAMPLE_RATE)
        open_mix = max(0.0, min(1.0, (t - 0.22) / 0.14))
        moo_voice = (1.0 - open_mix) * (1.35 * nasal[i]) + open_mix * (
            1.15 * open_f1[i] + 0.78 * open_f2[i] + 0.28 * open_f3[i] + 0.22 * glottal[i]
        )
        # 변신 반짝임 차임
        chime = 0.0
        for idx, cf in enumerate(chime_freqs):
            ct = t - idx * 0.045
            if 0.0 <= ct < 0.45:
                c_env = math.exp(-ct * 8.5) * min(1.0, ct / 0.008)
                chime += c_env * math.sin(2.0 * math.pi * cf * ct) * 0.09
        samples[i] = moo_voice * 0.88 + chime
    return samples


def synth_button_click():
    # 깔끔하고 경쾌한 원목 마림바 UI 클릭음 (~0.10s)
    dur = 0.10
    n = int(dur * SAMPLE_RATE)
    samples = [0.0] * n
    for i in range(n):
        t = i / float(SAMPLE_RATE)
        env1 = math.exp(-t * 48.0) * min(1.0, t / 0.003)
        tone1 = math.sin(2.0 * math.pi * 587.33 * t) + 0.35 * math.sin(2.0 * math.pi * 1174.66 * t)
        dt2 = max(0.0, t - 0.022)
        env2 = math.exp(-dt2 * 52.0) * (1.0 if t >= 0.022 else 0.0)
        tone2 = math.sin(2.0 * math.pi * 880.0 * dt2)
        samples[i] = (0.55 * env1 * tone1 + 0.42 * env2 * tone2) * 0.75
    return samples


def midi_to_hz(midi_note):
    return 440.0 * (2.0 ** ((midi_note - 69.0) / 12.0))


def synth_bgm_lazy_room():
    # 120 BPM 8마디(정확히 16.0초) 심리스 루프 배경음악: 나른하고 아늑한 로파이 일렉트릭 피아노 + 워킹 베이스 + 통통 튀는 멜로디
    loop_dur = 16.0
    tail_dur = 1.5
    total_n = int((loop_dur + tail_dur) * SAMPLE_RATE)
    loop_n = int(loop_dur * SAMPLE_RATE)
    buf = [0.0] * total_n

    def add_epiano(start_sec, dur_sec, midi_note, amp):
        f = midi_to_hz(midi_note)
        i0 = int(start_sec * SAMPLE_RATE)
        length = int(dur_sec * SAMPLE_RATE)
        for k in range(length):
            idx = i0 + k
            if idx >= total_n:
                break
            dt = k / float(SAMPLE_RATE)
            env = min(1.0, dt / 0.015) * math.exp(-dt * 1.65)
            bell = math.exp(-dt * 9.0) * 0.24 * math.sin(2.0 * math.pi * f * 3.0 * dt)
            warm = math.sin(2.0 * math.pi * f * dt) + 0.28 * math.sin(2.0 * math.pi * f * 2.0 * dt)
            buf[idx] += amp * env * (warm + bell)

    def add_bass(start_sec, dur_sec, midi_note, amp):
        f = midi_to_hz(midi_note)
        i0 = int(start_sec * SAMPLE_RATE)
        length = int(dur_sec * SAMPLE_RATE)
        for k in range(length):
            idx = i0 + k
            if idx >= total_n:
                break
            dt = k / float(SAMPLE_RATE)
            env = min(1.0, dt / 0.018) * math.exp(-dt * 2.6) * min(1.0, max(0.0, (dur_sec - dt) / 0.03))
            buf[idx] += amp * env * (math.sin(2.0 * math.pi * f * dt) + 0.18 * math.sin(4.0 * math.pi * f * dt))

    def add_pluck(start_sec, dur_sec, midi_note, amp):
        f = midi_to_hz(midi_note)
        i0 = int(start_sec * SAMPLE_RATE)
        length = int(dur_sec * SAMPLE_RATE)
        for k in range(length):
            idx = i0 + k
            if idx >= total_n:
                break
            dt = k / float(SAMPLE_RATE)
            env = min(1.0, dt / 0.006) * math.exp(-dt * 5.8)
            tone = math.sin(2.0 * math.pi * f * dt) + 0.42 * math.sin(2.0 * math.pi * f * 2.0 * dt)
            buf[idx] += amp * env * tone

    # 8마디 화성 진행 (마디당 2.0초, 1박=0.5초):
    # Fmaj7 | Em7 | Dm7 | Cmaj7 | Bbmaj7 | Am7 | Gm7 | C9sus4
    chords = [
        (0.0, [53, 57, 60, 64]),
        (2.0, [52, 55, 59, 62]),
        (4.0, [50, 53, 57, 60]),
        (6.0, [48, 52, 55, 59]),
        (8.0, [58, 62, 65, 69]),
        (10.0, [57, 60, 64, 67]),
        (12.0, [55, 58, 62, 65]),
        (14.0, [55, 58, 60, 62]),
    ]
    for bar_t, notes in chords:
        for idx, n_midi in enumerate(notes):
            add_epiano(bar_t + idx * 0.03, 1.95, n_midi, 0.085)
        add_epiano(bar_t + 1.25, 0.72, notes[1], 0.045)
        add_epiano(bar_t + 1.25, 0.72, notes[3], 0.045)

    bass_notes = [
        (0.0, 41), (1.0, 48), (1.5, 45),
        (2.0, 40), (3.0, 47), (3.5, 43),
        (4.0, 38), (5.0, 45), (5.5, 41),
        (6.0, 36), (7.0, 43), (7.5, 45),
        (8.0, 46), (9.0, 41), (9.5, 45),
        (10.0, 45), (11.0, 40), (11.5, 43),
        (12.0, 43), (13.0, 38), (13.5, 41),
        (14.0, 36), (15.0, 43), (15.5, 40),
    ]
    for bt, bm in bass_notes:
        add_bass(bt, 0.85, bm, 0.16)

    melody = [
        (0.5, 72), (1.0, 69), (1.5, 65),
        (2.5, 71), (3.0, 67), (3.5, 64),
        (4.25, 65), (4.75, 69), (5.25, 72), (5.75, 69),
        (6.5, 67), (7.25, 64),
        (8.5, 74), (9.0, 72), (9.5, 69),
        (10.5, 72), (11.0, 69), (11.5, 67),
        (12.25, 65), (12.75, 67), (13.25, 69), (13.75, 72),
        (14.5, 67), (15.25, 69),
    ]
    for mt, mm in melody:
        add_pluck(mt, 0.55, mm, 0.105)

    # 루프 끝 여운(16.0~17.5s)을 루프 앞부분(0.0~1.5s)에 더해 이음매 없는 순환을 만든다.
    samples = buf[:loop_n]
    tail_n = total_n - loop_n
    for i in range(tail_n):
        samples[i] += buf[loop_n + i]
    return samples


SOUNDS = [
    ("SFX_Eat.wav", "SW_ELB_Eat", "eat_sound", False, synth_eat),
    ("SFX_Chew.wav", "SW_ELB_Chew", "chew_sound", False, synth_chew),
    ("SFX_LieDown.wav", "SW_ELB_LieDown", "lie_down_sound", False, synth_lie_down),
    ("SFX_TransformMoo.wav", "SW_ELB_TransformMoo", "transform_sound", False, synth_transform_moo),
    ("SFX_ButtonClick.wav", "SW_ELB_ButtonClick", "button_click_sound", False, synth_button_click),
    ("BGM_LazyRoom.wav", "SW_ELB_BgmLazyRoom", "background_music", True, synth_bgm_lazy_room),
]


def ensure_wav_and_sound_wave(wav_name, asset_name, is_looping, synth_fn):
    wav_path = os.path.join(RAW_AUDIO_DIR, wav_name)
    asset_path = f"{AUDIO_ASSET_DIR}/{asset_name}"
    wav_exists = os.path.isfile(wav_path)
    asset_exists = ue.EditorAssetLibrary.does_asset_exist(asset_path)
    log(f"{wav_name} -> {asset_path} (WAV {'있음' if wav_exists else '생성'}, 에셋 {'있음' if asset_exists else '임포트'}, 루프={is_looping})")

    if not APPLY:
        return None
    # --new-only: 이미 있는 소리와 게임 모드 Blueprint는 건드리지 않고 새 소리와 사운드 데이터 에셋만 갱신한다.
    if NEW_ONLY and wav_exists and asset_exists:
        return ue.load_asset(asset_path)

    if REBUILD or not wav_exists:
        write_wav(wav_path, synth_fn())

    if REBUILD or not asset_exists:
        task = ue.AssetImportTask()
        task.set_editor_property("filename", wav_path)
        task.set_editor_property("destination_path", AUDIO_ASSET_DIR)
        task.set_editor_property("destination_name", asset_name)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", True)
        ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

    sound_wave = ue.load_asset(asset_path)
    if sound_wave is None:
        raise RuntimeError(f"SoundWave 임포트 실패: {asset_path}")

    sound_wave.set_editor_property("looping", is_looping)
    if not ue.EditorAssetLibrary.save_loaded_asset(sound_wave, only_if_is_dirty=False):
        raise RuntimeError(f"SoundWave 저장 실패: {asset_path}")
    return sound_wave


def ensure_sound_config_data_asset(imported_waves):
    exists = ue.EditorAssetLibrary.does_asset_exist(SOUND_CONFIG_PATH)
    log(f"사운드 데이터 에셋: {SOUND_CONFIG_PATH} ({'갱신' if exists else '생성'})")
    if not APPLY:
        return None

    if exists:
        config = ue.load_asset(SOUND_CONFIG_PATH)
    else:
        factory = ue.DataAssetFactory()
        factory.set_editor_property("data_asset_class", ue.ELB_SoundConfigDataAsset)
        config = ue.AssetToolsHelpers.get_asset_tools().create_asset(
            "DA_ELB_SoundConfig", AUDIO_ASSET_DIR, ue.ELB_SoundConfigDataAsset, factory
        )
    if config is None:
        raise RuntimeError(f"사운드 데이터 에셋 생성 실패: {SOUND_CONFIG_PATH}")

    for _, asset_name, prop_name, _, _ in SOUNDS:
        config.set_editor_property(prop_name, imported_waves[asset_name])

    if not ue.EditorAssetLibrary.save_loaded_asset(config, only_if_is_dirty=False):
        raise RuntimeError(f"사운드 데이터 에셋 저장 실패: {SOUND_CONFIG_PATH}")
    return config


def assign_to_game_mode(sound_config):
    log(f"{GAME_MODE_BP}.sound_config -> {SOUND_CONFIG_PATH}")
    if not APPLY:
        return

    bp = ue.load_asset(GAME_MODE_BP)
    if bp is None:
        raise RuntimeError(f"게임 모드 Blueprint를 찾지 못했습니다: {GAME_MODE_BP}")

    cdo = ue.get_default_object(bp.generated_class())
    cdo.set_editor_property("sound_config", sound_config)
    ue.BlueprintEditorLibrary.compile_blueprint(bp)
    if not ue.EditorAssetLibrary.save_loaded_asset(bp, only_if_is_dirty=False):
        raise RuntimeError(f"게임 모드 Blueprint 저장 실패: {GAME_MODE_BP}")


def main():
    log("모드: " + ("적용" if APPLY else "미리보기 (--apply를 주면 적용)"))
    try:
        imported = {}
        for wav_name, asset_name, _, is_looping, synth_fn in SOUNDS:
            imported[asset_name] = ensure_wav_and_sound_wave(wav_name, asset_name, is_looping, synth_fn)
        config = ensure_sound_config_data_asset(imported)
        if not NEW_ONLY:
            assign_to_game_mode(config)
        log("완료")
    finally:
        if QUIT:
            ue.SystemLibrary.quit_editor()


main()
