#include "ConfigTemplates/CGConfigTemplatesCustomization.h"

#include "CGConfigTemplatesObject.h"

#include "DetailCategoryBuilder.h"
#include "DetailLayoutBuilder.h"

TSharedRef<IDetailCustomization> FCGConfigTemplatesCustomization::MakeInstance()
{
	return MakeShared<FCGConfigTemplatesCustomization>();
}

void FCGConfigTemplatesCustomization::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
	IDetailCategoryBuilder& Category = DetailBuilder.EditCategory(
		"Templates",
		NSLOCTEXT("CGConfigTemplates", "TemplatesCategory", "配置模板"),
		ECategoryPriority::Important);

	Category.AddProperty(GET_MEMBER_NAME_CHECKED(UCGConfigTemplatesObject, LumenConfig));
	Category.AddProperty(GET_MEMBER_NAME_CHECKED(UCGConfigTemplatesObject, PathTracingConfig));
	Category.AddProperty(GET_MEMBER_NAME_CHECKED(UCGConfigTemplatesObject, AOVConfig));
	Category.AddProperty(GET_MEMBER_NAME_CHECKED(UCGConfigTemplatesObject, IDConfig));
}
