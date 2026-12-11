# AVR-LA Capacitive Client

## Features
- 12 capacitive touch inputs
- i2c client interface
    - read/and write to cap data
- int output when all sensor measurments are complete
- sync input to trigger measurement all cap sensors to syncronize all devices
    - needs to be fast

## TODO
- TESTING:
    - test i2c read and write
        - test read indexes
        - test write to threshold value
    - change delta size to 16b
    - test interrupt output
- NEXT FEATURE
    - add i2c offset from GPIO feature
- PENDING DEV FEATURES
    - add sync feature
        - document w/o driven shield
        - enable driven shield on all AVRs and compare

