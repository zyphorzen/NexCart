import { Link, useNavigate, useParams } from "react-router-dom";

import { createAdminProduct, updateAdminProduct } from "../api/products";
import { parsePositiveInteger } from "../catalog/productQuery";
import {
  buildProductInput,
  emptyProductFormValues,
  productToFormValues,
  type ProductFormValues,
} from "../catalog/productValidation";
import { ProductForm } from "../components/catalog/ProductForm";
import { CatalogTabs } from "../components/catalog/CatalogTabs";
import { useAdminProduct } from "../hooks/useAdminProduct";
import { useAllAdminCategories } from "../hooks/useAllAdminCategories";

export function ProductFormPage() {
  const params = useParams();
  const navigate = useNavigate();
  const rawId = params.id;
  const isEdit = rawId !== undefined;
  const productId = rawId === undefined ? null : (parsePositiveInteger(rawId) ?? null);
  const { state: categoriesState, retry: retryCategories } = useAllAdminCategories();
  const { state: productState, retry: retryProduct } = useAdminProduct(
    isEdit ? productId : null,
  );

  const handleSubmit = async (values: ProductFormValues): Promise<void> => {
    const input = buildProductInput(values);
    if (isEdit) {
      if (productId === null) {
        return;
      }
      await updateAdminProduct(productId, input);
      await navigate("/products", { replace: true, state: { notice: "Product updated." } });
      return;
    }
    await createAdminProduct(input);
    await navigate("/products", { replace: true, state: { notice: "Product created." } });
  };

  const title = isEdit ? "Edit product" : "New product";
  const invalidProduct = isEdit && (productId === null || productState.status === "not_found");
  const productError = isEdit && productState.status === "error" ? productState : null;
  const loading =
    categoriesState.status === "loading" ||
    (isEdit && productState.status === "loading" && !invalidProduct && productError === null);

  return (
    <section className="space-y-6">
      <header>
        <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">Catalog</p>
        <h1 className="mt-2 text-3xl font-bold tracking-tight text-slate-900">{title}</h1>
        <p className="mt-3 max-w-2xl text-sm leading-6 text-slate-600 sm:text-base">
          {isEdit
            ? "Update product details, pricing, visibility, and image ordering."
            : "Add a product to the catalog with pricing, category, and imagery."}
        </p>
      </header>

      <CatalogTabs />

      {invalidProduct && (
        <div className="rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm">
          <h2 className="text-xl font-bold tracking-tight text-slate-900">Product not found</h2>
          <p className="mt-2 text-sm text-slate-600">
            This product does not exist or was removed from the catalog.
          </p>
          <Link
            to="/products"
            className="mt-5 inline-flex rounded-lg bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700"
          >
            Back to products
          </Link>
        </div>
      )}

      {productError !== null && (
        <div
          role="alert"
          className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800"
        >
          <p>{productError.message}</p>
          <div className="mt-3 flex flex-wrap gap-3">
            <button
              type="button"
              onClick={retryProduct}
              className="inline-flex rounded-lg bg-rose-700 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-rose-800"
            >
              Try again
            </button>
            <Link
              to="/products"
              className="inline-flex rounded-lg border border-rose-300 bg-white px-3 py-2 text-sm font-medium text-rose-800 transition-colors hover:bg-rose-100"
            >
              Back to products
            </Link>
          </div>
        </div>
      )}

      {!invalidProduct && productError === null && categoriesState.status === "error" && (
        <div
          role="alert"
          className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800"
        >
          <p>{categoriesState.message}</p>
          <button
            type="button"
            onClick={retryCategories}
            className="mt-3 inline-flex rounded-lg bg-rose-700 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-rose-800"
          >
            Try loading categories again
          </button>
        </div>
      )}

      {!invalidProduct && productError === null && loading && (
        <div
          role="status"
          aria-live="polite"
          className="rounded-2xl border border-slate-200 bg-white p-8 text-sm font-medium text-slate-600 shadow-sm"
        >
          Loading product form...
        </div>
      )}

      {!invalidProduct &&
        productError === null &&
        categoriesState.status === "success" &&
        (!isEdit || productState.status === "success") && (
          <ProductForm
            key={isEdit && productState.status === "success" ? productState.product.id : "new"}
            categories={categoriesState.categories}
            initialValues={
              isEdit && productState.status === "success"
                ? productToFormValues(productState.product)
                : emptyProductFormValues
            }
            submitLabel={isEdit ? "Save changes" : "Create product"}
            submittingLabel={isEdit ? "Saving..." : "Creating..."}
            onSubmit={handleSubmit}
            cancelTo="/products"
          />
        )}
    </section>
  );
}
