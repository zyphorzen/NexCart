CREATE TABLE inventory_adjustments (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    product_id BIGINT UNSIGNED NOT NULL,
    delta INT NOT NULL,
    quantity_before INT UNSIGNED NOT NULL,
    quantity_after INT UNSIGNED NOT NULL,
    reason VARCHAR(255) NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    CONSTRAINT fk_inventory_adjustments_product_id FOREIGN KEY (product_id) REFERENCES products (id) ON DELETE CASCADE ON UPDATE CASCADE,
    CONSTRAINT chk_inventory_adjustments_delta_non_zero CHECK (delta <> 0),
    CONSTRAINT chk_inventory_adjustments_reason_not_empty CHECK (reason IS NULL OR CHAR_LENGTH(TRIM(reason)) > 0),
    INDEX idx_inventory_adjustments_product_id (product_id),
    INDEX idx_inventory_adjustments_created_at (created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
