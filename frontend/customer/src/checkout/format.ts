export interface AddressLike {
  address_line_1: string;
  address_line_2: string | null | undefined;
  city: string;
  state: string | null | undefined;
  postal_code: string;
  country_code: string;
}

export function formatAddressLines(address: AddressLike): string[] {
  const lines = [address.address_line_1];
  if (address.address_line_2 !== null && address.address_line_2 !== undefined && address.address_line_2.length > 0) {
    lines.push(address.address_line_2);
  }
  const locality = [address.city, address.state, address.postal_code]
    .filter((part): part is string => part !== null && part !== undefined && part.length > 0)
    .join(", ");
  lines.push(locality);
  lines.push(address.country_code);
  return lines;
}

export function formatOrderDate(value: string): string {
  const date = new Date(value);
  if (Number.isNaN(date.getTime())) {
    return value;
  }
  return new Intl.DateTimeFormat("en-US", {
    dateStyle: "medium",
    timeStyle: "short",
  }).format(date);
}

export function formatOrderStatus(status: string): string {
  return status.charAt(0).toUpperCase() + status.slice(1);
}
