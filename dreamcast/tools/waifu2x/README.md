`scale2x_art.bin` is the model `models/vgg_7/art/scale2.0x_model.json` of
[waifu2x](https://github.com/nagadomi/waifu2x) by nagadomi (MIT license, see `LICENSE`): 2x, for drawings, without noise
reduction. The weights are converted to numbers of 16 bits; the layout is described in `../hdtool.c` (`ModelLoad`), which
also runs the network.
