import os
import subprocess
import sys

# =================================================================
#  Batch Audio Converter for ESP32-A2DP Bluetooth
#  Requires: ffmpeg installed and available in system PATH
# =================================================================

def convert_wavs_for_a2dp(input_folder, output_folder):
    if not os.path.exists(output_folder):
        os.makedirs(output_folder)

    # Valid words based on requirement
    required_words = [
        "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", 
        "ten", "eleven", "twelve", "thirteen", "fourteen", "fifteen", 
        "sixteen", "seventeen", "eighteen", "nineteen",
        "twenty", "thirty", "forty", "fifty", "sixty", "seventy", "eighty", "ninety",
        "hundred", "thousand", "rupees", "received"
    ]

    print("ESP32-A2DP Audio Converter")
    print("Target Format: 44.1kHz, 16-bit, Stereo PCM WAV\n")

    files_processed = 0

    for word in required_words:
        input_file = None
        
        # Look for existing .wav, .mp3, or .m4a in input folder
        for ext in ['.wav', '.mp3', '.m4a']:
            potential_file = os.path.join(input_folder, f"{word}{ext}")
            if os.path.exists(potential_file):
                input_file = potential_file
                break
        
        if input_file:
            output_file = os.path.join(output_folder, f"{word}.wav")
            print(f"Converting: {input_file} -> {output_file}")
            
            # FFMPEG Command to force: 44100Hz, 16-bit PCM, 2 Channels (Stereo)
            cmd = [
                "ffmpeg", 
                "-i", input_file, 
                "-ac", "2",              # 2 Channels (Stereo)
                "-ar", "44100",          # 44.1 kHz sample rate
                "-sample_fmt", "s16",    # 16-bit signed PCM
                "-y",                    # Overwrite output file
                output_file
            ]
            
            try:
                subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=True)
                files_processed += 1
            except Exception as e:
                print(f"[ERROR] Failed to convert {word}. Do you have ffmpeg installed?")
                print(e)
        else:
            print(f"[MISSING] Could not find any recording for: '{word}' in {input_folder}")

    print(f"\nDone! Successfully formatted {files_processed}/{len(required_words)} files.")
    print(f"Upload the '{output_folder}' folder to your ESP32 using the LittleFS Data Upload Tool.")

if __name__ == "__main__":
    # Expects you to drop your raw recordings in 'raw_recordings' folder
    # Outputs perfectly formatted files to '../esp32/data'
    base_dir = os.path.dirname(os.path.abspath(__file__))
    input_dir = os.path.join(base_dir, "raw_recordings")
    output_dir = os.path.join(base_dir, "..", "esp32", "data")
    
    if not os.path.exists(input_dir):
        print(f"Creating folder: {input_dir}")
        os.makedirs(input_dir)
        print("Please place your raw voice recordings (.wav, .mp3, .m4a) in the 'raw_recordings' folder and run this script again.")
        sys.exit(0)
        
    convert_wavs_for_a2dp(input_dir, output_dir)
