export type ApiErrorCode =
  | "bad_request"
  | "validation_failed"
  | "unauthorized"
  | "forbidden"
  | "not_found"
  | "method_not_allowed"
  | "conflict"
  | "rate_limited"
  | "internal_error"
  | "service_unavailable";

export interface ApiErrorDetail {
  field: string;
  message: string;
}

export interface Pagination {
  page: number;
  per_page: number;
  total_items: number;
  total_pages: number;
}

export interface ApiMeta {
  pagination?: Pagination;
}

export interface ApiResponse<T> {
  data: T;
  meta?: ApiMeta;
}

export interface HealthStatus {
  status: string;
  database: string;
}

export type UserRole = "customer" | "admin";

export interface User {
  id: number;
  email: string;
  full_name: string;
  phone: string | null;
  role: UserRole;
  is_active: boolean;
  email_verified_at: string | null;
  created_at: string;
  updated_at: string;
}

export interface AuthTokens {
  token_type: string;
  access_token: string;
  refresh_token: string;
  expires_in: number;
}

export interface AuthSession extends AuthTokens {
  user: User;
}

export interface LoginInput {
  email: string;
  password: string;
}

export type AdminPermission =
  | "access_admin_area"
  | "manage_users"
  | "manage_categories"
  | "manage_products"
  | "manage_inventory"
  | "manage_orders"
  | "manage_payments"
  | "view_analytics";

export interface AdminAccess {
  role: "admin";
  permissions: AdminPermission[];
}

export interface Category {
  id: number;
  parent_id: number | null;
  name: string;
  slug: string;
  description: string | null;
  is_active: boolean;
  created_at: string;
  updated_at: string;
}

export interface ProductImage {
  id: number;
  url: string;
  alt_text: string | null;
  sort_order: number;
  created_at: string;
  updated_at: string;
}

export interface Product {
  id: number;
  category_id: number;
  name: string;
  slug: string;
  sku: string;
  description: string | null;
  price: string;
  is_active: boolean;
  images: ProductImage[];
  created_at: string;
  updated_at: string;
}

export type SortOrder = "asc" | "desc";
export type ProductSortField = "name" | "price" | "created_at" | "updated_at";
export type UserSortField = "created_at" | "updated_at" | "email" | "full_name";
export type CategorySortField = "name" | "created_at" | "updated_at";
export type InventorySortField =
  | "product_id"
  | "quantity_on_hand"
  | "quantity_available"
  | "updated_at";

export interface AdminProductListQuery {
  page?: number;
  per_page?: number;
  search?: string;
  category_id?: number;
  is_active?: boolean;
  min_price?: string;
  max_price?: string;
  sort_by?: ProductSortField;
  sort_order?: SortOrder;
}

export interface AdminCategoryListQuery {
  page?: number;
  per_page?: number;
  search?: string;
  parent_id?: number;
  is_active?: boolean;
  sort_by?: CategorySortField;
  sort_order?: SortOrder;
}

export interface AdminUserListQuery {
  page?: number;
  per_page?: number;
  search?: string;
  role?: UserRole;
  is_active?: boolean;
  sort_by?: UserSortField;
  sort_order?: SortOrder;
}

export interface UpdateUserInput {
  email?: string;
  full_name?: string;
  phone?: string | null;
  role?: UserRole;
  is_active?: boolean;
}

export interface ProductImageInput {
  url: string;
  alt_text?: string | null;
  sort_order?: number;
}

export interface CreateProductInput {
  category_id: number;
  name: string;
  slug?: string;
  sku: string;
  description?: string | null;
  price: string;
  is_active?: boolean;
  images?: ProductImageInput[];
}

export type UpdateProductInput = Partial<CreateProductInput>;

export interface CreateCategoryInput {
  name: string;
  slug?: string;
  description?: string | null;
  parent_id?: number | null;
  is_active?: boolean;
}

export type UpdateCategoryInput = Partial<CreateCategoryInput>;

export interface InventoryItem {
  id: number;
  product_id: number;
  quantity_on_hand: number;
  quantity_reserved: number;
  quantity_available: number;
  low_stock_threshold: number;
  is_low_stock: boolean;
  created_at: string;
  updated_at: string;
}

export interface InventoryAdjustment {
  id: number;
  product_id: number;
  delta: number;
  quantity_before: number;
  quantity_after: number;
  reason: string | null;
  created_at: string;
}

export interface AdminInventoryListQuery {
  page?: number;
  per_page?: number;
  product_id?: number;
  low_stock?: boolean;
  sort_by?: InventorySortField;
  sort_order?: SortOrder;
}

export interface InventoryAdjustmentListQuery {
  page?: number;
  per_page?: number;
}

export interface UpdateInventoryInput {
  low_stock_threshold: number;
}

export interface CreateInventoryAdjustmentInput {
  delta: number;
  reason?: string | null;
}

export type OrderStatus =
  | "pending"
  | "confirmed"
  | "processing"
  | "shipped"
  | "delivered"
  | "cancelled";

export type OrderSortField = "created_at" | "updated_at" | "total_amount";

export interface ShippingAddress {
  recipient_name: string;
  phone: string;
  address_line_1: string;
  address_line_2: string | null;
  city: string;
  state: string | null;
  postal_code: string;
  country_code: string;
}

export interface OrderItem {
  id: number;
  product_id: number;
  product_name: string;
  product_slug: string;
  product_sku: string;
  unit_price: string;
  quantity: number;
  line_total: string;
  created_at: string;
  updated_at: string;
}

export interface Order {
  id: number;
  user_id: number;
  status: OrderStatus;
  subtotal: string;
  total_amount: string;
  shipping_address: ShippingAddress;
  items: OrderItem[];
  cancelled_at: string | null;
  created_at: string;
  updated_at: string;
}

export interface AdminOrderListQuery {
  page?: number;
  per_page?: number;
  status?: OrderStatus;
  user_id?: number;
  sort_by?: OrderSortField;
  sort_order?: SortOrder;
}

export interface UpdateOrderStatusInput {
  status: OrderStatus;
}

export type PaymentStatus = "pending" | "paid" | "failed" | "cancelled" | "refunded";

export type PaymentSortField = "created_at" | "updated_at" | "amount";

export interface Payment {
  id: number;
  order_id: number;
  user_id: number;
  provider: string;
  provider_reference: string;
  idempotency_key: string;
  status: PaymentStatus;
  amount: string;
  currency: string;
  failure_reason: string | null;
  paid_at: string | null;
  created_at: string;
  updated_at: string;
}

export interface AdminPaymentListQuery {
  page?: number;
  per_page?: number;
  status?: PaymentStatus;
  order_id?: number;
  user_id?: number;
  provider?: string;
  sort_by?: PaymentSortField;
  sort_order?: SortOrder;
}

export interface AnalyticsSalesOverview {
  total_orders: number;
  total_items_sold: number;
  total_customers: number;
  gross_sales: string;
  average_order_value: string;
}

export interface AnalyticsRevenue {
  paid_payment_count: number;
  paid_revenue: string;
  pending_revenue: string;
  refunded_amount: string;
}

export interface AnalyticsOrderStatusStatistic {
  status: OrderStatus;
  order_count: number;
  total_amount: string;
}

export interface AnalyticsPaymentStatusStatistic {
  status: PaymentStatus;
  payment_count: number;
  total_amount: string;
}

export interface AnalyticsProductPerformance {
  product_id: number;
  product_name: string;
  product_sku: string;
  units_sold: number;
  revenue: string;
}

export interface AnalyticsInventoryStatistics {
  total_products: number;
  active_products: number;
  total_on_hand: number;
  total_reserved: number;
  total_available: number;
  low_stock_products: number;
  out_of_stock_products: number;
  inventory_value: string;
}

export interface AnalyticsReport {
  sales_overview: AnalyticsSalesOverview;
  revenue: AnalyticsRevenue;
  order_statistics: AnalyticsOrderStatusStatistic[];
  payment_statistics: AnalyticsPaymentStatusStatistic[];
  product_performance: AnalyticsProductPerformance[];
  inventory_statistics: AnalyticsInventoryStatistics;
}
