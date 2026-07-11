
## 0.8 `docs/LATENCY_NOTES.md`

```markdown
# Latency Notes

Real zero-latency digital audio is not possible.

The goal of DEDrum Studio is to reach latency low enough that it feels natural while playing electronic drums.

## Target Ranges

| Total Latency | Feel |
|---:|---|
| Under 10 ms | Good |
| 10-15 ms | Usable |
| 15-20 ms | Noticeable |
| Over 20 ms | Uncomfortable for drums |

## Test Log

| Date | Device | Driver/API | Sample Rate | Buffer Size | Result |
|---|---|---|---:|---:|---|
| TBD | TBD | TBD | TBD | TBD | TBD |

## Notes

Latency will depend on:

- Audio driver
- Buffer size
- Sample rate
- CPU load
- Sample engine design
- Whether the audio device supports low-latency operation