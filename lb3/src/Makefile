CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++20 -I.
TARGET = robot_game

SRCS = main.cpp \
       application/application.cpp \
       controller_manager/controller_manager.cpp \
       controller_manager/controller/factory_controller/factory_controller.cpp \
       controller_manager/controller/robot_controller/robot_controller.cpp \
       event_queue/event_queue.cpp \
       game_engine/game_engine.cpp \
       game_engine/ability/heal_ability/heal_ability.cpp \
       game_engine/ability/ranged_attack_ability/ranged_attack_ability.cpp \
       game_engine/ability/splash_attack_ability/splash_attack_ability.cpp \
       game_engine/ability/teleport_ability/teleport_ability.cpp \
       game_engine/field/cell.cpp \
       game_engine/field/field.cpp \
       game_engine/status/burn_status/burn_status.cpp \
       game_engine/status/item_giver_status/item_giver_status.cpp \
       game_engine/status/overload_status/overload_status.cpp \
       game_engine/status/shield_status/shield_status.cpp \
       game_engine/status/slow_status/slow_status.cpp \
       game_engine/unit/unit.cpp \
       game_engine/unit/building_unit/building_unit.cpp \
       game_engine/unit/building_unit/factory/factory.cpp \
       game_engine/unit/combat_unit/combat_unit.cpp \
       game_engine/unit/combat_unit/robot/robot.cpp \
       input_manager/input_manager.cpp \
       level_builder/level_builder.cpp \
       level_builder/fixed_level_strategy.cpp \
       logger/single_file_sink.cpp \
       logger/split_file_sink.cpp \
       save_manager/save_manager.cpp \
       vision/fog_of_war/fog_of_war.cpp \
       vision/game_vision/game_vision.cpp \
       vision/local_view/local_view.cpp \
       vision/view_builder/view_builder.cpp \
       visualizer/standard_render_style.cpp \
       visualizer/file_render_style.cpp

OBJS = $(SRCS:.cpp=.o)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(TARGET)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)