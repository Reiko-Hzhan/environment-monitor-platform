package com.environment.backend.entity;

import com.baomidou.mybatisplus.annotation.*;
import lombok.Data;
import java.math.BigDecimal;
import java.util.Date;

@Data
@TableName("tb_environment_data")
public class EnvironmentData {
    @TableId(type = IdType.AUTO)
    private Long id;
    private String deviceId;

    // 空气参数
    private BigDecimal airTemperature;    // 空气温度(℃)
    private BigDecimal airHumidity;       // 空气湿度(%RH)
    private Integer co2;                  // 二氧化碳浓度(ppm)
    private Integer airQuality;           // 空气质量指数
    private BigDecimal lightIntensity;    // 光照强度(lux)

    // 安全参数
    private BigDecimal smoke;             // 烟雾浓度(ppm)
    private Integer flame;                // 火焰检测（0无 1有）

    // 土壤参数
    private BigDecimal soilTemperature;   // 土壤温度(℃)
    private BigDecimal soilHumidity;      // 土壤湿度(%)
    private BigDecimal soilPh;            // 土壤pH值
    private BigDecimal soilNitrogen;      // 土壤氮含量(mg/kg)
    private BigDecimal soilPhosphorus;    // 土壤磷含量(mg/kg)
    private BigDecimal soilPotassium;     // 土壤钾含量(mg/kg)

    private Date collectTime;             // 设备采集时间
    @TableField(fill = FieldFill.INSERT)
    private Date createTime;              // 入库时间
}