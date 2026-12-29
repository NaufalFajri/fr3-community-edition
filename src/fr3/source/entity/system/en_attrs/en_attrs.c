/* \fr3\source\entity\system\en_attrs\en_attrs.c: attributes given to an entity when it is created, as (attribute, values...)
   lists. Names from FR2. */

#include <debug.h>
#include <entity.h>

#ifdef _WIN64
#define ARGUMENT_SIZE(type) 8
#else
#define ARGUMENT_SIZE(type) sizeof(type)
#endif

char *entity_attribute_database[NUM_ENTITY_ATTRS] =
{
	"ENTITY_ATTR_INVALID",
	"ENTITY_ATTR_CHILD_PRED",
	"ENTITY_ATTR_END",
	"ENTITY_ATTR_FIRST_CHILD",
	"ENTITY_ATTR_PARENT"
};

#ifdef __linux__
/* set_entity_attributes reads the arguments from memory, but here the first ones are in registers */
char *copy_entity_arguments(long long *copy, va_list args)
{
	int i = 0;

	while (i < MAX_ENTITY_ARGUMENTS - 3)
	{
		copy[i] = va_arg(args, long long);
		if ((int)copy[i++] == ENTITY_ATTR_END)
			break;
		copy[i++] = va_arg(args, long long);
		copy[i++] = va_arg(args, long long);
	}

	copy[i] = ENTITY_ATTR_END;
	return (char *)copy;
}
#endif

// FUNCTION: 0x4ed5d0
void set_entity_attributes(ENTITY *en, char *pargs)
{
	ENTITY *child;

	while (1)
	{
		ENTITY_ATTRIBUTES attr = *(ENTITY_ATTRIBUTES *)pargs;

		pargs += ARGUMENT_SIZE(ENTITY_ATTRIBUTES);
		switch (attr)
		{
			case ENTITY_ATTR_CHILD_PRED:
			{
				LIST_TYPES type = *(LIST_TYPES *)pargs;

				pargs += ARGUMENT_SIZE(LIST_TYPES);
				child = *(ENTITY **)pargs;
				pargs += ARGUMENT_SIZE(ENTITY *);
				fn_set_entity_child_pred[en->type][type](en, type, child);
				break;
			}
			case ENTITY_ATTR_END:
				return;
			case ENTITY_ATTR_FIRST_CHILD:
			{
				LIST_TYPES type = *(LIST_TYPES *)pargs;

				pargs += ARGUMENT_SIZE(LIST_TYPES);
				child = *(ENTITY **)pargs;
				pargs += ARGUMENT_SIZE(ENTITY *);
				fn_set_entity_first_child[en->type][type](en, type, child);
				break;
			}
			case ENTITY_ATTR_PARENT:
			{
				LIST_TYPES type = *(LIST_TYPES *)pargs;

				pargs += ARGUMENT_SIZE(LIST_TYPES);
				child = *(ENTITY **)pargs;
				pargs += ARGUMENT_SIZE(ENTITY *);
				fn_set_entity_parent[en->type][type](en, type, child);
				break;
			}
			default:
#line 128 "\fr3\source\entity\system\en_attrs\en_attrs.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Invalid entity attribute = %d", attr);
				break;
		}
	}
}

// FUNCTION: 0x4ed6a0
void set_entity_attribute_values(ENTITY *en, ...)
{
#ifdef __linux__
	long long copy[MAX_ENTITY_ARGUMENTS];
	va_list args;

	va_start(args, en);
	set_entity_attributes(en, copy_entity_arguments(copy, args));
	va_end(args);
#elif defined(_WIN64)
	va_list args;

	va_start(args, en);
	set_entity_attributes(en, args);
#else
	set_entity_attributes(en, (char *)(&en + 1));
#endif
}
