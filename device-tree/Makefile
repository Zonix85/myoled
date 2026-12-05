
DTC := dtc

TARGET := myoled.dtbo
SOURCE := myoled-overlay.dts

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(DTC) -@ -I dts -O dtb -o $@ $<

clean:
	rm -f $(TARGET)
