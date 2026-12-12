ifndef prefix
	prefix=/opt/obs
endif
ifndef INC
	INC=-I/opt/amj/include -I/opt/amj/include/amjCom
endif
ifndef LIB
	LIB=-L/opt/amj/lib
endif

LIBS=-lamjCom -lamjFourier -lamjInterferometry -lamjTime -lamjLog -lamjLogCom
LDFLAGS= $(LIB)

FLAGS=-std=c++20 -Wall -g $(INC)
CPPFLAGS=$(FLAGS)

CPP=g++ $(CPPFLAGS)

DATAPROCESSOR_SRC=processor.C \
	../../protocol/src/DataProcessorProtocol.C \
	../../protocol/src/DataProcessorFormat.C
DATAPROCESSOR_OBJ=$(DATAPROCESSOR_SRC:.C=.o)
#	../../shared/src/Phasors.C \
#DataProcessorBaselineSim.C \

all: DataProcessor

DataProcessor: $(DATAPROCESSOR_OBJ)
	$(CPP) -o $@ $^ $(LDFLAGS) $(LIBS)

install: all
	- mkdir -p $(prefix)/bin
	cp DataProcessor $(prefix)/bin

uninstall:
	- rm $(prefix)/bin/DataProcessor
	- rmdir $(prefix)/bin
	- rmdir $(prefix)

clean:
	- rm DataProcessor
	- rm $(DATAPROCESSOR_OBJ)

distclean: clean
