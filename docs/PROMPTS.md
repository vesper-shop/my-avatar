# 生图提示词

工具是 Gemini 网页版的 Nano Banana 3。先出 01，选定后作为参考图上传，再逐张出其余各图，原图存进 `input/`。

## 角色描述（放在每条提示词开头）

```text
Original character "Vesper", an adult woman, 20 years old, 167 cm, about 7 heads tall, with a young-adult face and adult proportions, lively and charming. Clean modern anime style, crisp line art, soft cel shading.
Hair: very long, straight with a slight wave, warm black at the roots fading to pale gold at the tips. Light, thin bangs parted off-centre; both eyes fully visible.
Eyes: both eyes identical, almond-shaped, bright and curious. Each iris fades from night blue at the top to amber gold at the bottom, with a slim vertical pupil.
Cat features: black cat ears with cream inner fur. The tip of the ear on HER left side is softly folded; the other ear is upright. One long slim black tail with a pale gold tip.
Accessory: one small gold four-pointed star hair clip at the temple on HER right side. One small plain gold cross pendant on a thin chain.
Outfit: loose cream hoodie with pale gold hood lining, warm-charcoal pleated skirt ending at mid-to-upper thigh, fully opaque black leggings, cream slouchy scrunched socks, chunky black ankle boots. Modest casual streetwear.
Do not add: goggles, glasses, mismatched eyes, choker, collar, bell, school uniform, text, logo, watermark.
```

## 01 主立绘

```text
Full-body character illustration, front view, lively and cute pose: weight on one leg, leaning slightly forward, one hand waving beside her face, the other hand in the hoodie pocket, tail curved up happily, bright playful smile. Entire figure from ear tips to boots inside the frame, with margin. Plain light grey background, even lighting. Square image. One figure only.
```

## 02–10 建模参考图

每条都以这段收尾：

```text
Use the attached image as the only character reference; keep the same face, hair, outfit, colours and proportions. No perspective, no foreshortening. Flat even lighting, no cast shadows. Plain light grey background. Square image. One figure only, no text.
```

02–05 全身，06–09 头部，视角依次为：

- 正面 `front view`
- 她的左侧 `exact left profile, her face pointing to the left edge of the image`
- 她的右侧 `exact right profile, her face pointing to the right edge of the image`
- 背面 `back view`

全身：

```text
Orthographic model-sheet view for 3D modelling: [视角]. Strict T-pose: arms straight out horizontally at shoulder height, palms down, five fingers visible and slightly spread, legs straight, feet flat and slightly apart. Neutral expression, mouth closed. Hair hangs straight down. The tail is lowered behind her and stays fully visible. Camera at mid-body height. Full figure centred with margin, same scale in every view.
```

头部：

```text
Orthographic head close-up for 3D modelling: [视角]. Head perfectly level, neutral expression, mouth closed, eyes open looking straight ahead. Show the full ears and crop at the upper chest. Same crop and scale in every view.
```

10 露额正脸，用来量眼睛和下巴：

```text
Orthographic front head close-up. All hair is pulled back and tied behind the head: no bangs, no strands over the forehead, eyes, cheeks or jaw. Head perfectly level, neutral expression, mouth closed, eyes open looking straight ahead.
```

## 验收

- 成年人的脸和比例；两只眼睛颜色相同；左耳折、右耳立；星星发夹在她右侧。
- 四视图的头顶、眼线、下巴、腰线、鞋底高度一致，左右侧面不是互为镜像。
- 五指完整，没有多余的尾巴、文字或水印。
