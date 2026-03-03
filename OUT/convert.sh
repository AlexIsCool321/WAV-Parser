#/bin/bash

read -p "Please input the MP3 file name. (no extension):" file

ffmpeg -i "$file.mp3" -ac 1 -ar 44100 -sample_fmt s16 "$file.wav"