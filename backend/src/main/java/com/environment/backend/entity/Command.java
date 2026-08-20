package com.environment.backend.entity;

import com.baomidou.mybatisplus.annotation.*;
import lombok.Data;
import java.util.Date;

@Data
@TableName("tb_command")
public class Command {
    @TableId(type = IdType.AUTO)
    private Long id;
    private String deviceId;
    private String commandType;
    private String commandValue;
    private String source;           // manual / ai / rule
    private Long adviceId;           // 关联AI建议ID，手动命令可为空
    private Integer status;          // 0待发送 1已发送 2成功 3失败
    private Date sendTime;
    private Date executeTime;
    private String resultMessage;
    @TableField(fill = FieldFill.INSERT)
    private Date createTime;
}