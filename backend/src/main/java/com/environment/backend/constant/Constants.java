package com.environment.backend.constant;

import java.util.Arrays;
import java.util.List;
import java.util.Map;

public class Constants {
    public static final Map<String, List<String>> CAPABILITIES = Map.of(
            "sensors", Arrays.asList(
                    "air_temperature", "air_humidity", "co2", "air_quality", "light_intensity",
                    "soil_temperature", "soil_humidity", "soil_ph", "soil_nitrogen", "soil_phosphorus", "soil_potassium",
                    "smoke", "flame"
            ),
            "actuators", Arrays.asList(
                    "light", "fan", "pump", "buzzer",
                    "heater", "humidifier", "alarm",
                    "backup", "backup_1", "backup_2", "backup_3", "backup_4"
            )
    );
}