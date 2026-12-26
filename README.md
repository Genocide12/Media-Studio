# Media Studio

Open-source-first, code-driven video production studio / Студия программного производства видео.

**Status / Статус:** NextGen • «Я хотел всего одного кота» / Cat overflow. CPU renderer, 20 s at 60 fps.

## Channels / Каналы

| Channel | Focus / Тематика |
|---|---|
| LeGENdary | Sports / Спорт |
| LeGENd | History / История |
| Genius | Science / Наука |
| NextGen | AI and coding / ИИ и разработка |
| ReGENesis | Self-development / Саморазвитие |
| GENtelligence | Business, voxel animation / Бизнес, кубическая анимация |

## Production priorities / Приоритеты производства

1. NextGen
2. GENtelligence
3. LeGENd

Remaining channels (LeGENdary, Genius, ReGENesis) follow; their relative order is not yet specified.

## Shared visual identity / Общий визуальный стиль

All six channels use original Minecraft-inspired voxel characters and environments, with distinct casts, palettes and sets. Все шесть каналов используют оригинальную кубическую 3D-анимацию в духе Minecraft. Общий движок, индивидуальные персонажи и декорации. Motion graphics complement the voxel world. No proprietary Minecraft assets without permission.

## Planned architecture / Архитектура

- HyperFrames and Remotion: motion graphics, subject to license review.
- Three.js and Blender: 3D scenes.
- FFmpeg: encoding and audio assembly.
- Five-second preview, review, final render and automated quality checks.
- Vertical 1080x1920 and horizontal 1920x1080, target 60 fps.
- No paid APIs without owner approval.

## Asset policy / Политика ресурсов

Third-party skills, fonts, music and sound packs must not be committed until redistribution rights are verified. Keep original archives local. Do not commit credentials.

Сторонние навыки, шрифты, музыка и звуки публикуются только после проверки прав на распространение. Не публиковать ключи доступа.

## NextGen · Cat overflow

A small 3D comedy about the difference between `while True` and `for i in range(3)`. The example assumes a game provides `spawn_cat()`. Camera, characters, city and lighting are procedural. The older Blender experiment remains in render/nextgen.py.

Комедия о циклах в Python. В примере функция `spawn_cat()` создаёт одного кота в вымышленной игре. Сцена и персонажи рисуются программно. На обычном процессоре можно собрать весь ролик без Blender и видеокарты.

### Render / Сборка

Use a fresh checkout on Linux with Bash, g++ (C++17, OpenMP), FFmpeg with libx264 and ffprobe. Run from the repository root. Generated files with the same names are overwritten.

```bash
# 5 seconds · 540 × 960 · generated sound effects · Python 3
bash render/preview.sh

# All 1,200 frames · 1080 × 1920
bash render/render.sh
```

GitHub Actions checks all 300 frames, both stream durations and the decoded sound level every second. Download the MP4 from the run’s **Artifacts**. В GitHub Actions собирается пятисекундный фрагмент с клавиатурой и мяуканьем. Полная версия с титрами, музыкой и личной озвучкой собирается локально. Аудиоматериалы автора остаются за пределами репозитория.

### Titles and sound / Титры и звук

For the optional final pass install Python 3, Pillow and NumPy. Supply your own local assets directory outside the checkout with fonts/Unbounded-800.ttf, fonts/JetBrainsMono.ttf, bgm/02_*.mp3 (20 s, 96 BPM) and sfx subdirectories matching render/mix.py. The project does not distribute these files. Only use assets you have rights to use.

После полной сборки укажи путь к локальной папке assets из своего комплекта монтажа. Для титров нужны шрифты Unbounded и JetBrains Mono. Музыка и эффекты остаются вне репозитория.

```bash
bash render/finish.sh /path/to/assets NextGen-Cats.mp4
```
