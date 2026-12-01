# CoPlace

CoPlace lets you explore co-location patterns on point-of-interest data that change
from month to month. It runs on ten months of Foursquare check-ins in New York
(April 2012 to January 2013). The C++ core is compiled to WebAssembly, so the whole
demo runs in the browser and needs no server.

**Live demo:** https://imdhiep.github.io/coplace-demo/

In the demo you can

1. pick two or three place types, for example Clothing Store and Coffee Shop, and see
   the score of the pattern in any month with an error bound and the exact value,
2. drop a new place on the map and see how the score would change, or color the whole
   map by how much a new place would raise the score,
3. pick a month and see why the score changed since the month before, split into
   places that opened, places that closed, places whose check-ins changed and places
   that gained or lost a neighbor, with the places that contributed most.

The score of a pattern is the share of all check-ins at places of the pattern's
types that fall in places with every other type of the pattern within 200 m. It
pools over the types of the pattern the intra-utility ratio of high-utility
co-location mining (Wang, Tran and Do, ACM TKDD 18(1), 2023,
https://doi.org/10.1145/3617378). It is not the adaptive utility participation
index of that paper, which takes a minimum over the types. The core estimates the
score from a sample of 300 places per type. Each place keeps the same random number
in every month, so the samples of two months differ only where the data differ.

## Layout

| Path | Content |
|---|---|
| `core/include/colo`, `core/src` | C++17 library: data, grid index, pattern search, exact miner, sampler, estimator, error bounds, gain of a new place, change attribution, `DemoSession` |
| `core/tests` | unit tests against brute-force results |
| `core/apps` | experiment programs |
| `web/wasm` | C entry points of the WebAssembly module and its build script |
| `web/colo.js`, `web/page_template.html` | loader of the module and the page (display only) |
| `web/build_pages.py` | assembles the site in `docs/` |
| `prep` | scripts that turn the raw check-ins into `data/` |
| `data` | prepared data: types, places, monthly snapshots, map origin |
| `docs` | the built site served by GitHub Pages |

## Build and test the core

```
cd core
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j
./colo_tests
```

## Build the site

The WebAssembly build needs clang, wasm-ld and the wasm32-wasi C and C++ libraries
(on Ubuntu: `apt install clang lld wasi-libc libc++-dev-wasm32 libclang-rt-dev-wasm32`).

```
web/wasm/build.sh                       # writes web/colo.wasm
python3 web/build_pages.py              # writes docs/
python3 web/build_pages.py --standalone # also writes build/CoPlace_demo.html
```

To try the site locally, serve `docs/` over HTTP, for example with
`python3 -m http.server --directory docs`, and open http://localhost:8000.
`build/CoPlace_demo.html` is one file with everything inlined. OpenStreetMap does
not serve map tiles to a page opened straight from disk, so serve it over HTTP too.

## Data

The check-ins are the New York part of the Foursquare dataset of D. Yang, D. Zhang,
V. W. Zheng and Z. Yu, "Modeling user activity preference by leveraging user spatial
temporal characteristics in LBSNs", IEEE Trans. Syst. Man Cybern. Syst. 45(1), 2015.
`prep/prepare_nyc.py` keeps the 60 most common types without generic ones such as
Home, closes a place after three months without a check-in, and uses the number of
check-ins so far as the utility of a place. It writes one snapshot per month.

```
python3 prep/prepare_nyc.py dataset_TSMC2014_NYC.txt data
```

## Experiments

```
cd core/build && mkdir -p ../../results
./run_new_place ../../data ../../results 9 200 3 4,9,5,10 100,300,1000 10 5
./run_change ../../data ../../results 200 3 100,300,1000 10 20
```

## Credits

Map tiles © OpenStreetMap contributors. Maps drawn with Leaflet
(BSD 2-Clause, see `web/vendor/LICENSE-leaflet.txt`).
