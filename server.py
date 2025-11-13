import os, subprocess, datetime, requests, wave, logging, threading, pyaudio
from flask import Flask, request, jsonify, send_file
from gtts import gTTS
from anyascii import anyascii
from unidecode import unidecode
from langdetect import detect
from pypinyin import lazy_pinyin
import whisper

# ---------------------------------------------------------
# LOGGING
# ---------------------------------------------------------
logging.basicConfig(level=logging.DEBUG, format="%(asctime)s [%(levelname)s] %(message)s")
log = logging.getLogger(__name__)

app = Flask(__name__)

LIBRETRANSLATE_URL = "http://127.0.0.1:5001/translate"
FFMPEG_PATH = (
    r"C:\Users\ryann\OneDrive\Desktop\TinyTranslator\TinyCircuitProject\TinyCircuitServer"
    r"\Serverbackend\ffmpeg\ffmpeg-8.0-full_build\bin\ffmpeg.exe"
)

# Make sure Whisper can find ffmpeg
os.environ["PATH"] += ";" + os.path.dirname(FFMPEG_PATH)

AUDIO_DIR = os.path.join(os.getcwd(), "audio")
TMP_DIR = os.path.join(os.getcwd(), "tmp")
os.makedirs(AUDIO_DIR, exist_ok=True)
os.makedirs(TMP_DIR, exist_ok=True)

whisper_model = whisper.load_model("base")
short_counter = 1

# ---------------------------------------------------------
# RECORDING GLOBALS
# ---------------------------------------------------------
audio_interface = pyaudio.PyAudio()
recording_stream = None
record_frames = []
is_recording = False

def start_mic_recording():
    global recording_stream, record_frames, is_recording

    FORMAT = pyaudio.paInt16
    CHANNELS = 1
    RATE = 16000
    CHUNK = 1024

    log.info("Starting microphone recording...")

    record_frames = []
    is_recording = True

    recording_stream = audio_interface.open(
        format=FORMAT,
        channels=CHANNELS,
        rate=RATE,
        input=True,
        frames_per_buffer=CHUNK,
        stream_callback=lambda in_data, frame_count, time_info, status: (
            record_frames.append(in_data), pyaudio.paContinue
        )[1],
    )

def stop_mic_recording():
    global recording_stream, record_frames, is_recording

    if not is_recording:
        return None

    log.info("Stopping microphone recording")

    is_recording = False
    recording_stream.stop_stream()
    recording_stream.close()

    timestamp = datetime.datetime.now().strftime("%Y-%m-%d_%H-%M-%S")
    wav_path = os.path.join(TMP_DIR, f"mic_{timestamp}.wav")

    wf = wave.open(wav_path, "wb")
    wf.setnchannels(1)
    wf.setsampwidth(audio_interface.get_sample_size(pyaudio.paInt16))
    wf.setframerate(16000)
    wf.writeframes(b"".join(record_frames))
    wf.close()

    log.info(f"Saved mic recording to {wav_path}")
    return wav_path

# ---------------------------------------------------------
# HELPERS: transliterate, translate, TTS
# ---------------------------------------------------------
def transliterate_safe(text):
    if not text:
        return ""
    if text.isascii():
        return text
    try:
        lang = detect(text)
    except Exception:
        lang = "auto"
    if lang.startswith("zh"):
        try:
            return " ".join(lazy_pinyin(text))
        except Exception:
            pass
    try:
        return anyascii(text)
    except Exception:
        return unidecode(text)

def run_translation(text, src, tgt):
    try:
        r = requests.post(
            LIBRETRANSLATE_URL,
            json={"q": text, "source": src, "target": tgt},
            timeout=10,
        )
        if r.ok:
            return r.json().get("translatedText", "")
        return ""
    except Exception:
        log.exception("Translation failed")
        return ""

def generate_tts(text, lang, wav_path):
    try:
        mp3_path = os.path.join(TMP_DIR, "tts.mp3")
        tts = gTTS(text, lang=lang)
        tts.save(mp3_path)

        cmd = [
            FFMPEG_PATH,
            "-y", "-hide_banner", "-loglevel", "error",
            "-i", mp3_path,
            "-ar", "16000",
            "-ac", "1",
            "-acodec", "pcm_s16le",
            wav_path,
        ]
        subprocess.run(cmd, check=True)
        return True

    except Exception:
        log.exception("TTS failed")
        return False

# ---------------------------------------------------------
# ROUTES
# ---------------------------------------------------------
@app.route("/start_record", methods=["POST"])
def start_record():
    threading.Thread(target=start_mic_recording).start()
    return jsonify({"status": "recording_started"})

@app.route("/stop_record", methods=["POST"])
def stop_record():
    wav_path = stop_mic_recording()
    if not wav_path:
        return jsonify({"error": "no recording"}), 400

    log.info("Running Whisper transcription...")
    try:
        result = whisper_model.transcribe(wav_path)
        text = result.get("text", "").strip()
        detected_lang = result.get("language", "")
    except Exception as e:
        log.exception("Whisper transcription failed")
        return jsonify({"error": "transcription failed", "details": str(e)}), 500

    return jsonify({
        "source_text": text,
        "source_language": detected_lang,
        "recording_file": os.path.basename(wav_path)
    })

@app.route("/translate_and_tts", methods=["POST"])
def translate_and_tts():
    text = request.form.get("text", "")
    tgt = request.form.get("target_language", "en")

    translated = run_translation(text, "auto", tgt)
    display = transliterate_safe(translated)
    
    timestamp = datetime.datetime.now().strftime("%Y-%m-%d_%H-%M-%S")
    wav_file = f"tts_{timestamp}.wav"
    wav_path = os.path.join(AUDIO_DIR, wav_file)

    if not generate_tts(translated or text, tgt, wav_path):
        return jsonify({"error": "TTS failed"}), 500

    return jsonify({
        "source_text": text,
        "output_language": tgt,
        "translated_text": translated,
        "display_text": display,
        "audio_file": wav_file
    })

@app.route("/get_audio/<fname>")
def get_audio(fname):
    path = os.path.join(AUDIO_DIR, fname)
    if not os.path.exists(path):
        return jsonify({"error": "file not found"}), 404
    return send_file(path, mimetype="audio/wav")

# ---------------------------------------------------------
# MAIN
# ---------------------------------------------------------
if __name__ == "__main__":
    log.info("Starting upgraded Flask server...")
    app.run(host="0.0.0.0", port=5000, debug=True)