# demo_openamp

A series of demos and best practices for the Toradex Verdin i.MX 8M Plus

Branch `am64`: `app_emw` runs on the phyBOARD-Electra AM64x, see [app_emw/README.md](app_emw/README.md).
The other demos and the instructions below are for the Verdin i.MX 8M Plus.

## References

- [Toradex Verdin i.MX 8M Plus](https://www.toradex.com/de/computer-on-modules/verdin-arm-family/nxp-imx-8m-plus)
- [Toradex Mallow carrier board](https://www.toradex.com/products/carrier-board/mallow-carrier-board)

## How to use

On torizon@verdin-imx8mp-08910183:~$

```bash
git clone https://github.com/yocto-openamp/demo_openamp
cd demo_openamp/app_emw
uv venv
. .venv/bin/activate
uv sync --all-extras
./run_0_codegeneration.sh
./run_1_build_full.sh
./run_2_start_gui.sh
```

Now open http://localhost:8000

