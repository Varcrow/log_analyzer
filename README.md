# log_analyzer

When managing networks it's common to drown in tons of traffic logs. Log analyzer will extract the important bits for you
eliminating the need to sift through endless files for anomalies.

![log_analyzer screenshot](docs/screenshot.png)

## Features

- Log parsing summary
- Brute force detection based on a passed threshold
- Printed stats based on IPs

## Building

Requires CMake 3.21+ and a C++17 compiler.

```bash
cmake -S . -B build
cmake --build build
```

## Usage

Currently log_analyzer only supports the following format: 2026-12-10 08:15:02 [FAILED | SUCCESS] [action (login)] user=[username] ip=000.0.000.00

```bash
log_analyzer --file [your log file] --threshold [your desired threshold for bruteforce warnings]
```
## Misc
This project was built with Clargs for parsing command line arguments which is one of my libraries
Check it out here: [Clargs](https://github.com/Varcrow/clargs.git)

## License

MIT. See [LICENSE](LICENSE).
